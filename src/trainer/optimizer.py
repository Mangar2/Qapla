"""The optimizer of the training: Adam with positive-negative momentum and lookahead.

Written for this trainer from the published methods:

* Adam, Kingma and Ba, 2015: the step of a weight is the running mean of its gradients, divided by the
  root of the running mean of their squares.
* Positive-negative momentum, Xie et al., ICML 2021. Two running means take turns, one gets the odd
  steps and the other the even ones. The step follows (1 + b) * the one just updated - b * the other,
  divided by sqrt((1 + b)^2 + b^2), which keeps the noise of the step at its size. Here b is 1.
* Lookahead, Zhang et al., NeurIPS 2019. The training moves the fast weights; every few steps they and a
  second, slow copy meet in the middle. The slow weights are the calmer ones and become the net.
"""

import math

import torch

MEAN_DECAY = 0.9            # of the gradients; a mean only sees every other step, so it decays by the square
SQUARE_DECAY = 0.999        # of their squares
EPSILON = 1e-7
NOISE_SCALE = 1 / math.sqrt(5)      # 1 / sqrt((1 + b)^2 + b^2) for b = 1
MERGE_EVERY = 5             # steps between two meetings of the fast and the slow weights


class LookaheadAdam(torch.optim.Optimizer):
    """While training, the model holds the fast weights. use_slow_weights() puts the slow ones into it, to
    measure or to write a net, and use_fast_weights() goes back. A state may be saved in either position:
    the parameter group remembers which one it was.
    """

    def __init__(self, parameters, lr):
        super().__init__(parameters, {'lr': lr, 'steps': 0, 'slow_in_model': False})
        # Not part of the saved state: a resumed run counts its first MERGE_EVERY steps anew.
        self.steps_to_merge = MERGE_EVERY
        for group in self.param_groups:
            for weights in group['params']:
                self.state[weights] = {
                    'means': [torch.zeros_like(weights), torch.zeros_like(weights)],
                    'squares': torch.zeros_like(weights),
                    'other_weights': weights.detach().clone(),
                }

    @torch.no_grad()
    def step(self):
        self.use_fast_weights()
        self.steps_to_merge -= 1
        merge = self.steps_to_merge == 0
        if merge:
            self.steps_to_merge = MERGE_EVERY
        for group in self.param_groups:
            group['steps'] += 1
            for weights in group['params']:
                if weights.grad is None:
                    continue
                self._descend(weights, group['steps'], group['lr'])
                if merge:
                    slow = self.state[weights]['other_weights']
                    slow.add_(weights).mul_(0.5)
                    weights.copy_(slow)

    def _descend(self, weights, steps, lr):
        """One step of the fast weights. Running means start at zero and are too small at first; dividing by
        what their decay has let in so far corrects that."""
        state, gradient = self.state[weights], weights.grad
        squares = state['squares']
        squares.mul_(SQUARE_DECAY).addcmul_(gradient, gradient, value=1 - SQUARE_DECAY)
        spread = squares.sqrt().div_(math.sqrt(1 - SQUARE_DECAY ** steps)).add_(EPSILON)

        fresh, stale = state['means'][steps % 2], state['means'][1 - steps % 2]
        decay = MEAN_DECAY ** 2
        fresh.mul_(decay).add_(gradient, alpha=1 - decay)
        updates = (steps + 1) // 2          # of the fresh mean, this one included
        direction = (2 * fresh - stale).mul_(NOISE_SCALE)
        weights.addcdiv_(direction, spread, value=-lr / (1 - decay ** updates))

    def use_slow_weights(self):
        self._hold(slow=True)

    def use_fast_weights(self):
        self._hold(slow=False)

    def _hold(self, slow):
        for group in self.param_groups:
            if group['slow_in_model'] == slow:
                continue
            group['slow_in_model'] = slow
            for weights in group['params']:
                state = self.state[weights]
                weights.data, state['other_weights'] = state['other_weights'], weights.data
