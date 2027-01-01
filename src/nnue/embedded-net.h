/**
 * @license
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.

 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.

 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 * @author Volker Böhm
 * @copyright Copyright (c) 2026 Volker Böhm
 * @Overview
 * The net compiled into the engine, the default net of a build with QAPLA_USE_NNUE.
 * Generated - do not edit: tmp/curve/embed-net.py (Linux; the format of chess-tools embedbin) from
 *     test/nnue/milestones/nnue-q1234-02abcd-03ab-l16-no16-b75-rs135-40m-v6.5.0-e800.nnue (md5 8f6d1267...)
 * Net: q1234-02abcd-03ab-l16-no16-b75-rs135 (trainer 6.5.0, epoch 800), shape (2 x 256) x 16 x 32 x 1 with 8 layer
 * stacks - all of parts 01 and 02 of the 100 M book (HCE against HCE, depth 9 WDL) plus quarters 03a and 03b (Qapla
 * HCE against Spike 1.4.3), with the 10 M set, without sets 1-6, WDL weight 0.75, the result corrected by the one
 * expected from the value (--result-scale 135), Qapla 2.0.0-008, 2027-01-01.
 */

#pragma once

#include <cstdint>

extern const uint32_t QaplaEmbeddedNetSize;
extern const uint32_t QaplaEmbeddedNet[];
