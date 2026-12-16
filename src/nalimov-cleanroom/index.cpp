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
 * @Overview
 * Index computation, see index.h. Section numbers refer to spec/nalimov-format.md.
 */

#include "index.h"

#include <algorithm>
#include <array>
#include <initializer_list>
#include <utility>
#include <vector>

namespace QaplaNalimov::Detail {

	namespace {

		constexpr int FILE_A = 0;
		constexpr int FILE_H = 7;
		constexpr uint8_t NOT_ALLOWED = 255;

		inline int fileOf(int s) { return s & 7; }
		inline int rankOf(int s) { return s >> 3; }
		inline int mapDiagonal(int s) { return (s >> 3) | ((s & 7) << 3); }

		inline int64_t C2(int64_t n) { return n < 2 ? 0 : n * (n - 1) / 2; }
		inline int64_t C3(int64_t n) { return n < 3 ? 0 : n * (n - 1) * (n - 2) / 6; }

		/** exclude(s, S), spec 4.6: s minus the number of list squares below s. */
		inline int64_t ex(int s, std::initializer_list<int> list) {
			int64_t result = s;
			for (int x : list) result -= (x < s);
			return result;
		}

		/** pairIndex / tripleIndex, spec 4.7. Arguments ascending. */
		inline int64_t pairIndex(int64_t e1, int64_t e2) { return C2(e2) + e1; }
		inline int64_t tripleIndex(int64_t e1, int64_t e2, int64_t e3) { return C3(e3) + C2(e2) + e1; }

		inline void sortTwo(int& a, int& b) { if (a > b) std::swap(a, b); }
		inline void sortThree(int& a, int& b, int& c) {
			sortTwo(a, b); sortTwo(b, c); sortTwo(a, b);
		}

		inline bool adjacent(int a, int b) {
			return std::abs(fileOf(a) - fileOf(b)) <= 1 && std::abs(rankOf(a) - rankOf(b)) <= 1;
		}

		/** Group code of up to three descending types. */
		constexpr int GROUP_CODES = 3 * 6 * 6 * 6;
		inline int groupCode(int n, int t1, int t2, int t3) {
			return (((n - 1) * 6 + t1) * 6 + t2) * 6 + t3;
		}

		/** Everything that depends on nothing but the format, computed once. */
		struct StaticTables {
			int16_t kp1806[64][64];     // spec 4.3, -1 = invalid pair
			int16_t kp462[64][64];
			uint8_t msn[PIECE_TYPE_AMOUNT][64][64];     // moverSquareNumber [type][o][s], spec 4.4
			uint8_t allowedCount[PIECE_TYPE_AMOUNT][64];
			// prefix sums of cnt over king pairs, spec 4.5; [pawns][code], size pairs + 1
			std::vector<uint64_t> prefix[2][GROUP_CODES];

			StaticTables() {
				initKingPairs();
				initMovers();
				initGroups();
			}

			static bool inTriangle(int s) { return fileOf(s) <= 3 && rankOf(s) <= fileOf(s); }

			void initKingPairs() {
				int n1806 = 0, n462 = 0;
				for (int a = 0; a < 64; ++a) {
					for (int o = 0; o < 64; ++o) {
						kp1806[a][o] = -1;
						kp462[a][o] = -1;
						if (o == a || adjacent(a, o)) continue;
						if (fileOf(a) <= 3) kp1806[a][o] = int16_t(n1806++);
						if (inTriangle(a) && (rankOf(a) != fileOf(a) || rankOf(o) <= fileOf(o))) {
							kp462[a][o] = int16_t(n462++);
						}
					}
				}
			}

			static bool attacksByContact(int type, int s, int o) {
				const int df = fileOf(o) - fileOf(s);
				const int dr = rankOf(o) - rankOf(s);
				switch (type) {
				case PAWN:
					return (o == s + 7 && fileOf(s) != FILE_A) || (o == s + 9 && fileOf(s) != FILE_H);
				case KNIGHT:
					return (std::abs(df) == 1 && std::abs(dr) == 2) || (std::abs(df) == 2 && std::abs(dr) == 1);
				case BISHOP:
					return std::abs(df) == 1 && std::abs(dr) == 1;
				case ROOK:
					return std::abs(df) + std::abs(dr) == 1;
				case QUEEN:
					return std::abs(df) <= 1 && std::abs(dr) <= 1 && (df != 0 || dr != 0);
				default:
					return false;
				}
			}

			void initMovers() {
				for (int t = 0; t < PIECE_TYPE_AMOUNT; ++t) {
					const bool pawnLike = (t == NONE || t == PAWN);
					for (int o = 0; o < 64; ++o) {
						int number = 0;
						for (int s = 0; s < 64; ++s) {
							bool allowed = !(pawnLike && (s < 8 || s > 55)) && s != o && !attacksByContact(t, s, o);
							msn[t][o][s] = allowed ? uint8_t(number++) : NOT_ALLOWED;
						}
						allowedCount[t][o] = uint8_t(number);
					}
				}
			}

			/** cnt(k, o) of spec 4.5 for one type combination. */
			uint64_t groupCount(int n, const int* types, int k, int o) const {
				int64_t c[3];
				for (int i = 0; i < n; ++i) {
					c[i] = allowedCount[types[i]][o] - (msn[types[i]][o][k] != NOT_ALLOWED ? 1 : 0);
				}
				if (n == 1) return uint64_t(c[0]);
				if (n == 2) return uint64_t(types[0] == types[1] ? C2(c[0]) : c[0] * c[1]);
				if (types[0] == types[1] && types[1] == types[2]) return uint64_t(C3(c[0]));
				if (types[0] == types[1]) return uint64_t(C2(c[0]) * c[2]);
				if (types[1] == types[2]) return uint64_t(c[0] * C2(c[1]));
				return uint64_t(c[0] * c[1] * c[2]);
			}

			void buildPrefix(int pawns, int n, const int* types) {
				std::vector<uint64_t>& p = prefix[pawns][groupCode(n, types[0], n > 1 ? types[1] : 0, n > 2 ? types[2] : 0)];
				p.clear();
				uint64_t sum = 0;
				for (int a = 0; a < 64; ++a) {
					for (int o = 0; o < 64; ++o) {
						const int number = pawns ? kp1806[a][o] : kp462[a][o];
						if (number < 0) continue;
						p.push_back(sum);
						sum += groupCount(n, types, a, o);
					}
				}
				p.push_back(sum);
			}

			void initGroups() {
				for (int pawns = 0; pawns < 2; ++pawns) {
					for (int t1 = 0; t1 < PIECE_TYPE_AMOUNT; ++t1) {
						int one[1] = { t1 };
						buildPrefix(pawns, 1, one);
						for (int t2 = 0; t2 <= t1; ++t2) {
							int two[2] = { t1, t2 };
							buildPrefix(pawns, 2, two);
							for (int t3 = 0; t3 <= t2; ++t3) {
								int three[3] = { t1, t2, t3 };
								buildPrefix(pawns, 3, three);
							}
						}
					}
				}
			}
		};

		const StaticTables& staticTables() {
			static const StaticTables instance;
			return instance;
		}

		/**
		 * Evaluates the formulas of one table. Any building block that has no value for
		 * the given squares sets `bad`; the result is then not used.
		 */
		class Indexer {
		public:
			Indexer(const StaticTables& st, bool pawns) : S(st), _pawns(pawns) {}

			bool bad = false;

			int64_t kingPair1806(int a, int o) {
				const int v = S.kp1806[a][o];
				if (v < 0) { bad = true; return 0; }
				return v;
			}
			int64_t kingPair462(int a, int o) {
				const int v = S.kp462[a][o];
				if (v < 0) { bad = true; return 0; }
				return v;
			}

			/** moverGroupN, spec 4.5. types descending; squares in the order of the types. */
			int64_t group(bool flip, int n, std::array<int, 3> types, int k, std::array<int, 3> sq, int o) {
				const int lowest = types[n - 1];
				if (flip && (lowest == PAWN || lowest == NONE)) {
					k ^= 0x38;
					o ^= 0x38;
					for (int i = 0; i < n; ++i) sq[i] ^= 0x38;
				}
				// identical types: squares ascending
				if (n == 2 && types[0] == types[1]) sortTwo(sq[0], sq[1]);
				if (n == 3) {
					if (types[0] == types[1] && types[1] == types[2]) sortThree(sq[0], sq[1], sq[2]);
					else if (types[0] == types[1]) sortTwo(sq[0], sq[1]);
					else if (types[1] == types[2]) sortTwo(sq[1], sq[2]);
				}
				const int pair = _pawns ? S.kp1806[k][o] : S.kp462[k][o];
				if (pair < 0) { bad = true; return 0; }

				int64_t nn[3], c[3];
				for (int i = 0; i < n; ++i) {
					const int t = types[i];
					const int s = sq[i];
					if (s < 0 || s > 63 || s == k) { bad = true; return 0; }
					const uint8_t number = S.msn[t][o][s];
					if (number == NOT_ALLOWED) { bad = true; return 0; }
					const bool kAllowed = S.msn[t][o][k] != NOT_ALLOWED;
					nn[i] = number - ((kAllowed && k < s) ? 1 : 0);
					c[i] = S.allowedCount[t][o] - (kAllowed ? 1 : 0);
				}

				int64_t offset;
				if (n == 1) {
					offset = nn[0];
				}
				else if (n == 2) {
					offset = (types[0] == types[1]) ? C2(nn[1]) + nn[0] : nn[0] * c[1] + nn[1];
				}
				else if (types[0] == types[1] && types[1] == types[2]) {
					offset = C3(nn[2]) + C2(nn[1]) + nn[0];
				}
				else if (types[0] == types[1]) {
					offset = (C2(nn[1]) + nn[0]) * c[2] + nn[2];
				}
				else if (types[1] == types[2]) {
					offset = (C2(nn[2]) + nn[1]) * c[0] + nn[0];
				}
				else {
					offset = (nn[0] * c[1] + nn[1]) * c[2] + nn[2];
				}
				return int64_t(prefixOf(n, types)[pair]) + offset;
			}

			int64_t group1(bool flip, int t1, int k, int s1, int o) {
				return group(flip, 1, { t1, 0, 0 }, k, { s1, 0, 0 }, o);
			}
			int64_t group2(bool flip, int t1, int t2, int k, int s1, int s2, int o) {
				return group(flip, 2, { t1, t2, 0 }, k, { s1, s2, 0 }, o);
			}
			int64_t group3(bool flip, int t1, int t2, int t3, int k, int s1, int s2, int s3, int o) {
				return group(flip, 3, { t1, t2, t3 }, k, { s1, s2, s3 }, o);
			}

			int64_t count1(int t1) const { return int64_t(prefixOf(1, { t1, 0, 0 }).back()); }
			int64_t count2(int t1, int t2) const { return int64_t(prefixOf(2, { t1, t2, 0 }).back()); }
			int64_t count3(int t1, int t2, int t3) const { return int64_t(prefixOf(3, { t1, t2, t3 }).back()); }

		private:
			const StaticTables& S;
			bool _pawns;

			const std::vector<uint64_t>& prefixOf(int n, std::array<int, 3> types) const {
				return S.prefix[_pawns ? 1 : 0][groupCode(n, types[0], n > 1 ? types[1] : 0, n > 2 ? types[2] : 0)];
			}
		};

		// ------------------------------------------------------------------
		// En passant numbers, spec 4.8. "towards A" / "towards H" cases other than the
		// last one of a helper require the capturing pawn not to stand on that edge file.
		// ------------------------------------------------------------------

		inline bool notA(int s) { return fileOf(s) != FILE_A; }
		inline bool notH(int s) { return fileOf(s) != FILE_H; }

		int64_t epCapture11W(int w, int /*b*/, int ep) {
			return (w + 7 == ep) ? fileOf(w) - 1 : fileOf(w) + 7;
		}

		int64_t epCapture11B(int /*w*/, int b, int ep) {
			return (b - 9 == ep) ? fileOf(b) - 1 : fileOf(b) + 7;
		}

		int64_t epCapture21W(int w1, int w2, int b, int ep) {
			sortTwo(w1, w2);
			const int e = ep + 8;
			auto r = [&](int s) { return ex(s, { b, ep, e }) - 8; };
			if (w1 + 7 == ep && notA(w1)) return fileOf(w1) - 1 + (r(w2) - 1) * 14;
			if (w1 + 9 == ep && notH(w1)) return fileOf(w1) + 7 + (r(w2) - 1) * 14;
			if (w2 + 7 == ep && notA(w2)) return fileOf(w2) - 1 + r(w1) * 14;
			return fileOf(w2) + 7 + r(w1) * 14;
		}

		/** No sorting inside: the caller passes w1 < w2. */
		int64_t epCapture21B(int w1, int w2, int b, int ep) {
			const int e = ep - 8;
			auto r = [&](int s) { return ex(s, { b, ep, e }) - 8; };
			if (b - 9 == ep && w1 == ep + 8 && notA(b)) return fileOf(b) - 1 + (r(w2) - 1) * 14;
			if (b - 9 == ep && notA(b)) return fileOf(b) - 1 + r(w1) * 14;
			if (w1 == ep + 8 && notH(b)) return fileOf(b) + 7 + (r(w2) - 1) * 14;
			return fileOf(b) + 7 + r(w1) * 14;
		}

		int64_t epCapture12W(int w, int b1, int b2, int ep) {
			if (b2 == ep - 8) std::swap(b1, b2);
			const int e = ep + 8;
			const int64_t r = ex(b2, { b1, w, ep, e }) - 8;
			if (w + 7 == ep && notA(w)) return fileOf(w) - 1 + r * 14;
			return fileOf(w) + 7 + r * 14;
		}

		int64_t epCapture12B(int /*w*/, int b1, int b2, int ep) {
			sortTwo(b1, b2);
			const int e = ep - 8;
			if (b1 - 9 == ep && notA(b1)) return fileOf(b1) - 1 + int64_t(b2 - 12) * 14;
			if (b1 - 7 == ep && notH(b1)) return fileOf(b1) + 7 + int64_t(b2 - 12) * 14;
			if (b2 - 9 == ep && notA(b2)) return fileOf(b2) - 1 + (ex(b1, { ep, e }) - 8) * 14;
			return fileOf(b2) + 7 + (ex(b1, { ep, e }) - 8) * 14;
		}

		int64_t epCapture22W(int w1, int w2, int b1, int b2, int ep) {
			if (b2 == ep - 8) std::swap(b1, b2);
			sortTwo(w1, w2);
			const int e = ep + 8;
			const int64_t R = (ex(b2, { b1, w1, w2, ep, e }) - 8) * 616;
			if (w1 + 7 == ep && notA(w1)) return fileOf(w1) - 1 + (ex(w2, { ep, e }) - 10) * 14 + R;
			if (w1 + 9 == ep && notH(w1)) return fileOf(w1) + 7 + (ex(w2, { ep, e }) - 10) * 14 + R;
			if (w2 + 7 == ep && notA(w2)) return fileOf(w2) - 1 + int64_t(w1 - 8) * 14 + R;
			return fileOf(w2) + 7 + int64_t(w1 - 8) * 14 + R;
		}

		int64_t epCapture31W(int w1, int w2, int w3, int /*b*/, int ep) {
			sortThree(w1, w2, w3);
			const int e = ep + 8;
			auto q = [&](int s) { return ex(s, { ep, e }) - 10; };
			if (w1 + 7 == ep && notA(w1)) return fileOf(w1) - 1 + (q(w2) + C2(q(w3))) * 14;
			if (w1 + 9 == ep && notH(w1)) return fileOf(w1) + 7 + (q(w2) + C2(q(w3))) * 14;
			if (w2 + 7 == ep && notA(w2)) return fileOf(w2) - 1 + (w1 - 8 + C2(q(w3))) * 14;
			if (w2 + 9 == ep && notH(w2)) return fileOf(w2) + 7 + (w1 - 8 + C2(q(w3))) * 14;
			if (w3 + 7 == ep && notA(w3)) return fileOf(w3) - 1 + (w1 - 8 + C2(w2 - 8)) * 14;
			return fileOf(w3) + 7 + (w1 - 8 + C2(w2 - 8)) * 14;
		}

		int64_t epCapture31B(int w1, int w2, int w3, int b, int ep) {
			if (w2 == ep + 8) std::swap(w1, w2);
			if (w3 == ep + 8) std::swap(w1, w3);
			sortTwo(w2, w3);
			const int e = ep - 8;
			auto r = [&](int s) { return ex(s, { w1, b, ep, e }) - 8; };
			if (b - 9 == ep && notA(b)) return fileOf(b) - 1 + (r(w2) + C2(r(w3))) * 14;
			return fileOf(b) + 7 + (r(w2) + C2(r(w3))) * 14;
		}

		// ------------------------------------------------------------------
		// Normalisation, spec 4.2
		// ------------------------------------------------------------------

		struct Squares {
			int wk, bk, w1, w2, w3, b1, b2, ep;
			bool hasEp;
		};

		void applyXor(Squares& s, int mask, int wCount, int bCount) {
			s.wk ^= mask; s.bk ^= mask;
			if (wCount > 0) s.w1 ^= mask;
			if (wCount > 1) s.w2 ^= mask;
			if (wCount > 2) s.w3 ^= mask;
			if (bCount > 0) s.b1 ^= mask;
			if (bCount > 1) s.b2 ^= mask;
			if (s.hasEp) s.ep ^= mask;
		}

		void applyDiagonal(Squares& s, int wCount, int bCount) {
			s.wk = mapDiagonal(s.wk); s.bk = mapDiagonal(s.bk);
			if (wCount > 0) s.w1 = mapDiagonal(s.w1);
			if (wCount > 1) s.w2 = mapDiagonal(s.w2);
			if (wCount > 2) s.w3 = mapDiagonal(s.w3);
			if (bCount > 0) s.b1 = mapDiagonal(s.b1);
			if (bCount > 1) s.b2 = mapDiagonal(s.b2);
		}

		void normalise(const TableInfo& table, Squares& s, bool wToMove, bool invert) {
			const int anchor = wToMove ? s.wk : s.bk;
			if (table.hasPawns) {
				const int mask = (fileOf(anchor) >= 4 ? 7 : 0) | (invert ? 0x38 : 0);
				applyXor(s, mask, table.wCount, table.bCount);
				return;
			}
			const int mask = (fileOf(anchor) >= 4 ? 7 : 0) | (rankOf(anchor) >= 4 ? 0x38 : 0);
			applyXor(s, mask, table.wCount, table.bCount);
			const int a = wToMove ? s.wk : s.bk;
			const int o = wToMove ? s.bk : s.wk;
			const bool inTriangle = rankOf(a) <= fileOf(a);
			const bool normal = inTriangle && (rankOf(a) != fileOf(a) || rankOf(o) <= fileOf(o));
			if (!normal) applyDiagonal(s, table.wCount, table.bCount);
		}

		// ------------------------------------------------------------------
		// The classes, spec 4.9 and 4.11
		// ------------------------------------------------------------------

		int64_t indexT21(const TableInfo& T, Indexer& X, const Squares& s, bool w) {
			const int t1 = T.t[0];
			if (w) return X.group1(false, t1, s.wk, s.w1, s.bk);
			if (t1 == PAWN) return X.group1(true, NONE, s.bk, s.w1, s.wk);
			return X.kingPair462(s.bk, s.wk) * 62 + ex(s.w1, { s.wk, s.bk });
		}

		int64_t indexT22(const TableInfo& T, Indexer& X, const Squares& s, bool w) {
			const int t1 = T.t[0], u1 = T.u[0];
			if (w) {
				if (t1 == PAWN && u1 == PAWN) {
					if (!s.hasEp) return X.group1(false, PAWN, s.wk, s.w1, s.bk) * 47 + ex(s.b1, { s.w1 }) - 8;
					return X.count1(PAWN) * 47 + X.kingPair1806(s.wk, s.bk) * 14 + epCapture11W(s.w1, s.b1, s.ep);
				}
				if (u1 == PAWN) return X.group1(false, t1, s.wk, s.w1, s.bk) * 48 + (s.b1 - 8);
				return X.group1(false, t1, s.wk, s.w1, s.bk) * 61 + ex(s.b1, { s.wk, s.bk, s.w1 });
			}
			if (t1 == PAWN && u1 == PAWN) {
				if (!s.hasEp) return X.group1(true, PAWN, s.bk, s.b1, s.wk) * 47 + ex(s.w1, { s.b1 }) - 8;
				return X.count1(PAWN) * 47 + X.kingPair1806(s.bk, s.wk) * 14 + epCapture11B(s.w1, s.b1, s.ep);
			}
			if (u1 == PAWN) return X.group1(true, PAWN, s.bk, s.b1, s.wk) * 61 + ex(s.w1, { s.wk, s.bk, s.b1 });
			return X.group1(false, u1, s.bk, s.b1, s.wk) * 61 + ex(s.w1, { s.wk, s.bk, s.b1 });
		}

		int64_t indexT31(const TableInfo& T, Indexer& X, Squares s, bool w) {
			const int t1 = T.t[0], t2 = T.t[1];
			if (w) return X.group2(false, t1, t2, s.wk, s.w1, s.w2, s.bk);
			if (t1 == PAWN) return X.group2(true, NONE, NONE, s.bk, s.w1, s.w2, s.wk);
			if (t2 == PAWN) return X.group1(true, NONE, s.bk, s.w2, s.wk) * 61 + ex(s.w1, { s.wk, s.bk, s.w2 });
			if (t1 == t2) {
				sortTwo(s.w1, s.w2);
				return X.kingPair462(s.bk, s.wk) * 1891 + pairIndex(ex(s.w1, { s.wk, s.bk }), ex(s.w2, { s.wk, s.bk }));
			}
			return X.kingPair462(s.bk, s.wk) * 3782 + ex(s.w1, { s.wk, s.bk }) * 61 + ex(s.w2, { s.wk, s.bk, s.w1 });
		}

		int64_t indexT32(const TableInfo& T, Indexer& X, Squares s, bool w) {
			const int t1 = T.t[0], t2 = T.t[1], u1 = T.u[0];
			if (w) {
				auto G = [&]() { return X.group2(false, t1, t2, s.wk, s.w1, s.w2, s.bk); };
				if (t1 == PAWN && t2 == PAWN && u1 == PAWN) {
					if (!s.hasEp) return G() * 46 + ex(s.b1, { s.w1, s.w2 }) - 8;
					return X.count2(PAWN, PAWN) * 46 + X.kingPair1806(s.wk, s.bk) * 616 + epCapture21W(s.w1, s.w2, s.b1, s.ep);
				}
				if (t2 == PAWN && u1 == PAWN) {
					if (!s.hasEp) return G() * 47 + ex(s.b1, { s.w2 }) - 8;
					return X.count2(t1, PAWN) * 47 + X.group1(false, t1, s.wk, s.w1, s.bk) * 14 + epCapture11W(s.w2, s.b1, s.ep);
				}
				if (u1 == PAWN) return G() * 48 + (s.b1 - 8);
				return G() * 60 + ex(s.b1, { s.wk, s.bk, s.w1, s.w2 });
			}
			if (t1 == PAWN && t2 == PAWN && u1 == PAWN) {
				sortTwo(s.w1, s.w2);
				if (!s.hasEp) {
					return X.group1(true, PAWN, s.bk, s.b1, s.wk) * 1081
						+ pairIndex(ex(s.w1, { s.b1 }) - 8, ex(s.w2, { s.b1 }) - 8);
				}
				return X.count1(PAWN) * 1081 + X.kingPair1806(s.bk, s.wk) * 616 + epCapture21B(s.w1, s.w2, s.b1, s.ep);
			}
			if (t2 == PAWN && u1 == PAWN) {
				if (!s.hasEp) {
					return X.group1(true, PAWN, s.bk, s.b1, s.wk) * 2820
						+ ex(s.w1, { s.wk, s.bk, s.w2, s.b1 }) * 47 + ex(s.w2, { s.b1 }) - 8;
				}
				return X.count1(PAWN) * 2820 + X.kingPair1806(s.bk, s.wk) * 812
					+ ex(s.w1, { s.wk, s.bk, s.w2, s.b1, s.ep, s.ep - 8 }) * 14 + epCapture11B(s.w2, s.b1, s.ep);
			}
			if (u1 == PAWN) {
				if (t1 == t2) {
					sortTwo(s.w1, s.w2);
					return X.group1(true, PAWN, s.bk, s.b1, s.wk) * 1830
						+ pairIndex(ex(s.w1, { s.wk, s.bk, s.b1 }), ex(s.w2, { s.wk, s.bk, s.b1 }));
				}
				return X.group1(true, PAWN, s.bk, s.b1, s.wk) * 3660
					+ ex(s.w1, { s.wk, s.bk, s.b1 }) * 60 + ex(s.w2, { s.wk, s.bk, s.w1, s.b1 });
			}
			if (t1 == PAWN) {   // t1 = t2 = PAWN
				sortTwo(s.w1, s.w2);
				return X.group1(true, u1, s.bk, s.b1, s.wk) * 1128 + pairIndex(s.w1 - 8, s.w2 - 8);
			}
			if (t2 == PAWN) {
				return X.group1(true, u1, s.bk, s.b1, s.wk) * 2880
					+ ex(s.w1, { s.wk, s.bk, s.w2, s.b1 }) * 48 + (s.w2 - 8);
			}
			if (t1 == t2) {
				sortTwo(s.w1, s.w2);
				return X.group1(false, u1, s.bk, s.b1, s.wk) * 1830
					+ pairIndex(ex(s.w1, { s.wk, s.bk, s.b1 }), ex(s.w2, { s.wk, s.bk, s.b1 }));
			}
			return X.group1(false, u1, s.bk, s.b1, s.wk) * 3660
				+ ex(s.w1, { s.wk, s.bk, s.b1 }) * 60 + ex(s.w2, { s.wk, s.bk, s.w1, s.b1 });
		}

		int64_t indexT41(const TableInfo& T, Indexer& X, Squares s, bool w) {
			const int t1 = T.t[0], t2 = T.t[1], t3 = T.t[2];
			if (w) return X.group3(false, t1, t2, t3, s.wk, s.w1, s.w2, s.w3, s.bk);
			if (t1 == PAWN) return X.group3(true, NONE, NONE, NONE, s.bk, s.w1, s.w2, s.w3, s.wk);
			if (t2 == PAWN) {
				return X.group2(true, NONE, NONE, s.bk, s.w2, s.w3, s.wk) * 60 + ex(s.w1, { s.wk, s.bk, s.w2, s.w3 });
			}
			if (t3 == PAWN) {
				if (t1 == t2) {
					sortTwo(s.w1, s.w2);
					return X.group1(true, NONE, s.bk, s.w3, s.wk) * 1830
						+ pairIndex(ex(s.w1, { s.wk, s.bk, s.w3 }), ex(s.w2, { s.wk, s.bk, s.w3 }));
				}
				return X.group1(true, NONE, s.bk, s.w3, s.wk) * 3660
					+ ex(s.w1, { s.wk, s.bk, s.w3 }) * 60 + ex(s.w2, { s.wk, s.bk, s.w1, s.w3 });
			}
			const int64_t kp = X.kingPair462(s.bk, s.wk);
			if (t1 == t2 && t2 == t3) {
				sortThree(s.w1, s.w2, s.w3);
				return kp * 37820 + tripleIndex(ex(s.w1, { s.wk, s.bk }), ex(s.w2, { s.wk, s.bk }), ex(s.w3, { s.wk, s.bk }));
			}
			if (t1 == t2) {
				sortTwo(s.w1, s.w2);
				return kp * 113460 + pairIndex(ex(s.w1, { s.wk, s.bk, s.w3 }), ex(s.w2, { s.wk, s.bk, s.w3 })) * 62
					+ ex(s.w3, { s.wk, s.bk });
			}
			if (t2 == t3) {
				sortTwo(s.w2, s.w3);
				return kp * 113460 + ex(s.w1, { s.wk, s.bk }) * 1830
					+ pairIndex(ex(s.w2, { s.wk, s.bk, s.w1 }), ex(s.w3, { s.wk, s.bk, s.w1 }));
			}
			return kp * 226920 + ex(s.w1, { s.wk, s.bk }) * 3660 + ex(s.w2, { s.wk, s.bk, s.w1 }) * 60
				+ ex(s.w3, { s.wk, s.bk, s.w1, s.w2 });
		}

		int64_t indexT33(const TableInfo& T, Indexer& X, Squares s, bool w) {
			const int t1 = T.t[0], t2 = T.t[1], u1 = T.u[0], u2 = T.u[1];
			const bool wPawn = (t2 == PAWN);
			const bool bPawn = (u2 == PAWN);
			if (w) {
				auto G = [&]() { return X.group2(false, t1, t2, s.wk, s.w1, s.w2, s.bk); };
				if (t1 == PAWN && t2 == PAWN && u1 == PAWN && u2 == PAWN) {
					if (!s.hasEp) {
						sortTwo(s.b1, s.b2);
						return G() * 1035 + pairIndex(ex(s.b1, { s.w1, s.w2 }) - 8, ex(s.b2, { s.w1, s.w2 }) - 8);
					}
					return X.count2(PAWN, PAWN) * 1035 + X.kingPair1806(s.wk, s.bk) * 26488
						+ epCapture22W(s.w1, s.w2, s.b1, s.b2, s.ep);
				}
				if (wPawn && u1 == PAWN && u2 == PAWN) {
					if (!s.hasEp) {
						sortTwo(s.b1, s.b2);
						return G() * 1081 + pairIndex(ex(s.b1, { s.w2 }) - 8, ex(s.b2, { s.w2 }) - 8);
					}
					return X.count2(t1, PAWN) * 1081 + X.group1(false, t1, s.wk, s.w1, s.bk) * 616
						+ epCapture12W(s.w2, s.b1, s.b2, s.ep);
				}
				if (wPawn && bPawn) {   // u1 != PAWN
					if (!s.hasEp) {
						return G() * 2773 + (ex(s.b2, { s.w2 }) - 8) * 59 + ex(s.b1, { s.wk, s.bk, s.w1, s.w2, s.b2 });
					}
					return X.count2(t1, PAWN) * 2773 + X.group1(false, t1, s.wk, s.w1, s.bk) * 798
						+ ex(s.b1, { s.wk, s.bk, s.w1, s.w2, s.b2, s.ep, s.ep + 8 }) * 14 + epCapture11W(s.w2, s.b2, s.ep);
				}
				if (wPawn) {   // no B pawn
					if (u1 == u2) {
						sortTwo(s.b1, s.b2);
						return G() * 1770 + pairIndex(ex(s.b1, { s.wk, s.bk, s.w1, s.w2 }), ex(s.b2, { s.wk, s.bk, s.w1, s.w2 }));
					}
					return G() * 3540 + ex(s.b2, { s.wk, s.bk, s.w1, s.w2 }) * 59 + ex(s.b1, { s.wk, s.bk, s.w1, s.w2, s.b2 });
				}
				if (bPawn) {   // no W pawn
					if (u1 == PAWN) {
						sortTwo(s.b1, s.b2);
						return G() * 1128 + pairIndex(s.b1 - 8, s.b2 - 8);
					}
					return G() * 2832 + int64_t(s.b2 - 8) * 59 + ex(s.b1, { s.wk, s.bk, s.w1, s.w2, s.b2 });
				}
				if (u1 == u2) {
					sortTwo(s.b1, s.b2);
					return G() * 1770 + pairIndex(ex(s.b1, { s.wk, s.bk, s.w1, s.w2 }), ex(s.b2, { s.wk, s.bk, s.w1, s.w2 }));
				}
				return G() * 3540 + ex(s.b1, { s.wk, s.bk, s.w1, s.w2 }) * 59 + ex(s.b2, { s.wk, s.bk, s.w1, s.w2, s.b1 });
			}

			const bool pawns = T.hasPawns;
			auto H = [&]() { return X.group2(pawns, u1, u2, s.bk, s.b1, s.b2, s.wk); };
			if (wPawn && u1 == PAWN && u2 == PAWN) {   // t1 != PAWN (kppkpp is symmetric)
				if (!s.hasEp) {
					return H() * 2714 + (ex(s.w2, { s.b1, s.b2 }) - 8) * 59 + ex(s.w1, { s.wk, s.bk, s.w2, s.b1, s.b2 });
				}
				return X.count2(PAWN, PAWN) * 2714 + X.kingPair1806(s.bk, s.wk) * 35112
					+ ex(s.w1, { s.wk, s.bk, s.w2, s.b1, s.b2, s.ep, s.ep - 8 }) * 616 + epCapture12B(s.w2, s.b1, s.b2, s.ep);
			}
			if (wPawn && bPawn) {   // u1 != PAWN
				if (!s.hasEp) {
					return H() * 2773 + (ex(s.w2, { s.b2 }) - 8) * 59 + ex(s.w1, { s.wk, s.bk, s.w2, s.b1, s.b2 });
				}
				return X.count2(u1, PAWN) * 2773 + X.group1(true, u1, s.bk, s.b1, s.wk) * 798
					+ ex(s.w1, { s.wk, s.bk, s.w2, s.b1, s.b2, s.ep, s.ep - 8 }) * 14 + epCapture11B(s.w2, s.b2, s.ep);
			}
			if (wPawn) {   // no B pawn
				return H() * 2832 + int64_t(s.w2 - 8) * 59 + ex(s.w1, { s.wk, s.bk, s.w2, s.b1, s.b2 });
			}
			if (t1 == t2) {   // B6, B8
				sortTwo(s.w1, s.w2);
				return H() * 1770 + pairIndex(ex(s.w1, { s.wk, s.bk, s.b1, s.b2 }), ex(s.w2, { s.wk, s.bk, s.b1, s.b2 }));
			}
			if (bPawn) {      // B7
				return H() * 3540 + ex(s.w2, { s.wk, s.bk, s.b1, s.b2 }) * 59 + ex(s.w1, { s.wk, s.bk, s.w2, s.b1, s.b2 });
			}
			return H() * 3540 + ex(s.w1, { s.wk, s.bk, s.b1, s.b2 }) * 59 + ex(s.w2, { s.wk, s.bk, s.b1, s.b2, s.w1 });
		}

		int64_t indexT42(const TableInfo& T, Indexer& X, Squares s, bool w) {
			const int t1 = T.t[0], t2 = T.t[1], t3 = T.t[2], u1 = T.u[0];
			if (w) {
				auto G = [&]() { return X.group3(false, t1, t2, t3, s.wk, s.w1, s.w2, s.w3, s.bk); };
				if (u1 == PAWN && t1 == PAWN) {
					if (!s.hasEp) return G() * 45 + ex(s.b1, { s.w1, s.w2, s.w3 }) - 8;
					return X.count3(PAWN, PAWN, PAWN) * 45 + X.kingPair1806(s.wk, s.bk) * 13244
						+ epCapture31W(s.w1, s.w2, s.w3, s.b1, s.ep);
				}
				if (u1 == PAWN && t2 == PAWN) {
					if (!s.hasEp) return G() * 46 + ex(s.b1, { s.w2, s.w3 }) - 8;
					return X.count3(t1, PAWN, PAWN) * 46 + X.group1(false, t1, s.wk, s.w1, s.bk) * 616
						+ epCapture21W(s.w2, s.w3, s.b1, s.ep);
				}
				if (u1 == PAWN && t3 == PAWN) {
					if (!s.hasEp) return G() * 47 + ex(s.b1, { s.w3 }) - 8;
					return X.count3(t1, t2, PAWN) * 47 + X.group2(false, t1, t2, s.wk, s.w1, s.w2, s.bk) * 14
						+ epCapture11W(s.w3, s.b1, s.ep);
				}
				if (u1 == PAWN) return G() * 48 + (s.b1 - 8);
				return G() * 59 + ex(s.b1, { s.wk, s.bk, s.w1, s.w2, s.w3 });
			}

			if (u1 == PAWN) {
				auto g = [&]() { return X.group1(true, PAWN, s.bk, s.b1, s.wk); };
				const int64_t c = X.count1(PAWN);
				if (t1 == PAWN) {
					sortThree(s.w1, s.w2, s.w3);
					if (!s.hasEp) {
						return g() * 16215 + tripleIndex(ex(s.w1, { s.b1 }) - 8, ex(s.w2, { s.b1 }) - 8, ex(s.w3, { s.b1 }) - 8);
					}
					return c * 16215 + X.kingPair1806(s.bk, s.wk) * 13244 + epCapture31B(s.w1, s.w2, s.w3, s.b1, s.ep);
				}
				if (t2 == PAWN) {
					sortTwo(s.w2, s.w3);
					if (!s.hasEp) {
						return g() * 63779 + ex(s.w1, { s.wk, s.bk, s.w2, s.w3, s.b1 }) * 1081
							+ pairIndex(ex(s.w2, { s.b1 }) - 8, ex(s.w3, { s.b1 }) - 8);
					}
					return c * 63779 + X.kingPair1806(s.bk, s.wk) * 35112
						+ ex(s.w1, { s.wk, s.bk, s.w2, s.w3, s.b1, s.ep, s.ep - 8 }) * 616 + epCapture21B(s.w2, s.w3, s.b1, s.ep);
				}
				if (t3 == PAWN) {
					if (t1 == t2) {
						sortTwo(s.w1, s.w2);
						if (!s.hasEp) {
							return g() * 83190 + pairIndex(ex(s.w1, { s.wk, s.bk, s.w3, s.b1 }), ex(s.w2, { s.wk, s.bk, s.w3, s.b1 })) * 47
								+ ex(s.w3, { s.b1 }) - 8;
						}
						const int e = s.ep - 8;
						return c * 83190 + X.kingPair1806(s.bk, s.wk) * 23142
							+ pairIndex(ex(s.w1, { s.wk, s.bk, s.w3, s.b1, s.ep, e }), ex(s.w2, { s.wk, s.bk, s.w3, s.b1, s.ep, e })) * 14
							+ epCapture11B(s.w3, s.b1, s.ep);
					}
					if (!s.hasEp) {
						return g() * 166380 + ex(s.w1, { s.wk, s.bk, s.w3, s.b1 }) * 2773
							+ ex(s.w2, { s.wk, s.bk, s.w1, s.w3, s.b1 }) * 47 + ex(s.w3, { s.b1 }) - 8;
					}
					return c * 166380 + X.kingPair1806(s.bk, s.wk) * 46284
						+ ex(s.w1, { s.wk, s.bk, s.w3, s.b1, s.ep, s.ep - 8 }) * 798
						+ ex(s.w2, { s.wk, s.bk, s.w1, s.w3, s.b1, s.ep, s.ep - 8 }) * 14 + epCapture11B(s.w3, s.b1, s.ep);
				}
				// no W pawn
				if (t1 == t2 && t2 == t3) {
					sortThree(s.w1, s.w2, s.w3);
					return g() * 35990 + tripleIndex(ex(s.w1, { s.wk, s.bk, s.b1 }), ex(s.w2, { s.wk, s.bk, s.b1 }), ex(s.w3, { s.wk, s.bk, s.b1 }));
				}
				if (t1 == t2) {
					sortTwo(s.w1, s.w2);
					return g() * 107970 + pairIndex(ex(s.w1, { s.wk, s.bk, s.b1 }), ex(s.w2, { s.wk, s.bk, s.b1 })) * 59
						+ ex(s.w3, { s.wk, s.bk, s.w1, s.w2, s.b1 });
				}
				if (t2 == t3) {
					sortTwo(s.w2, s.w3);
					return g() * 107970 + ex(s.w1, { s.wk, s.bk, s.b1 }) * 1770
						+ pairIndex(ex(s.w2, { s.wk, s.bk, s.w1, s.b1 }), ex(s.w3, { s.wk, s.bk, s.w1, s.b1 }));
				}
				return g() * 215940 + ex(s.w1, { s.wk, s.bk, s.b1 }) * 3540 + ex(s.w2, { s.wk, s.bk, s.w1, s.b1 }) * 59
					+ ex(s.w3, { s.wk, s.bk, s.w1, s.w2, s.b1 });
			}

			// B to move without a B pawn
			auto g = [&]() { return X.group1(T.hasPawns, u1, s.bk, s.b1, s.wk); };
			if (t1 == PAWN) {
				sortThree(s.w1, s.w2, s.w3);
				return g() * 17296 + tripleIndex(s.w1 - 8, s.w2 - 8, s.w3 - 8);
			}
			if (t2 == PAWN) {
				sortTwo(s.w2, s.w3);
				return g() * 66552 + ex(s.w1, { s.wk, s.bk, s.w2, s.w3, s.b1 }) * 1128 + pairIndex(s.w2 - 8, s.w3 - 8);
			}
			if (t3 == PAWN) {
				if (t1 == t2) {
					sortTwo(s.w1, s.w2);
					return g() * 84960 + pairIndex(ex(s.w1, { s.wk, s.bk, s.w3, s.b1 }), ex(s.w2, { s.wk, s.bk, s.w3, s.b1 })) * 48
						+ (s.w3 - 8);
				}
				return g() * 169920 + ex(s.w1, { s.wk, s.bk, s.w3, s.b1 }) * 2832 + ex(s.w2, { s.wk, s.bk, s.w1, s.w3, s.b1 }) * 48
					+ (s.w3 - 8);
			}
			if (t1 == t2 && t2 == t3) {
				sortThree(s.w1, s.w2, s.w3);
				return g() * 35990 + tripleIndex(ex(s.w1, { s.wk, s.bk, s.b1 }), ex(s.w2, { s.wk, s.bk, s.b1 }), ex(s.w3, { s.wk, s.bk, s.b1 }));
			}
			if (t1 == t2) {
				sortTwo(s.w1, s.w2);
				return g() * 107970 + pairIndex(ex(s.w1, { s.wk, s.bk, s.w3, s.b1 }), ex(s.w2, { s.wk, s.bk, s.w3, s.b1 })) * 61
					+ ex(s.w3, { s.wk, s.bk, s.b1 });
			}
			if (t2 == t3) {
				sortTwo(s.w2, s.w3);
				return g() * 107970 + ex(s.w1, { s.wk, s.bk, s.b1 }) * 1770
					+ pairIndex(ex(s.w2, { s.wk, s.bk, s.w1, s.b1 }), ex(s.w3, { s.wk, s.bk, s.w1, s.b1 }));
			}
			return g() * 215940 + ex(s.w1, { s.wk, s.bk, s.b1 }) * 3540 + ex(s.w2, { s.wk, s.bk, s.w1, s.b1 }) * 59
				+ ex(s.w3, { s.wk, s.bk, s.w1, s.w2, s.b1 });
		}

	}

	bool computeIndex(const TableInfo& table, IndexInput in, uint64_t& index) {
		const StaticTables& st = staticTables();

		// Symmetric tables with pawns, B to move: the W-to-move index of the exchanged
		// position (spec 4.11.4).
		if (in.wToMove == false && table.symmetric && table.hasPawns) {
			std::swap(in.wk, in.bk);
			for (int i = 0; i < 2; ++i) std::swap(in.w[i], in.b[i]);
			in.wToMove = true;
			in.invert = !in.invert;
		}

		Squares s{ in.wk, in.bk, in.w[0], in.w[1], in.w[2], in.b[0], in.b[1], in.ep, in.ep != NO_SQUARE };
		if (!table.hasPawns) s.hasEp = false;
		normalise(table, s, in.wToMove, in.invert);

		Indexer X(st, table.hasPawns);
		int64_t result = 0;
		switch (table.tableClass) {
		case TableClass::T21: result = indexT21(table, X, s, in.wToMove); break;
		case TableClass::T22: result = indexT22(table, X, s, in.wToMove); break;
		case TableClass::T31: result = indexT31(table, X, s, in.wToMove); break;
		case TableClass::T32: result = indexT32(table, X, s, in.wToMove); break;
		case TableClass::T41: result = indexT41(table, X, s, in.wToMove); break;
		case TableClass::T33: result = indexT33(table, X, s, in.wToMove); break;
		case TableClass::T42: result = indexT42(table, X, s, in.wToMove); break;
		}
		if (X.bad || result < 0) return false;
		index = uint64_t(result);
		return true;
	}

	uint64_t indexRange(const TableInfo& T, int side) {
		const StaticTables& st = staticTables();
		Indexer X(st, T.hasPawns);
		const int t1 = T.t[0], t2 = T.t[1], t3 = T.t[2], u1 = T.u[0], u2 = T.u[1];
		const bool w = (side == SIDE_W) || (T.symmetric && T.hasPawns);
		switch (T.tableClass) {
		case TableClass::T21:
			if (w) return uint64_t(X.count1(t1));
			if (t1 == PAWN) return uint64_t(X.count1(NONE));
			return 462 * 62;
		case TableClass::T22:
			if (t1 == PAWN) return uint64_t(X.count1(PAWN) * 47 + 1806 * 14);
			if (u1 == PAWN) return uint64_t(w ? X.count1(t1) * 48 : X.count1(PAWN) * 61);
			return uint64_t(w ? X.count1(t1) * 61 : X.count1(u1) * 61);
		case TableClass::T31:
			if (w) return uint64_t(X.count2(t1, t2));
			if (t1 == PAWN) return uint64_t(X.count2(NONE, NONE));
			if (t2 == PAWN) return uint64_t(X.count1(NONE) * 61);
			return t1 == t2 ? 462 * 1891 : 462 * 3782;
		case TableClass::T32:
			if (w) {
				if (t1 == PAWN && u1 == PAWN) return uint64_t(X.count2(PAWN, PAWN) * 46 + 1806 * 616);
				if (t2 == PAWN && u1 == PAWN) return uint64_t(X.count2(t1, PAWN) * 47 + X.count1(t1) * 14);
				if (u1 == PAWN) return uint64_t(X.count2(t1, t2) * 48);
				return uint64_t(X.count2(t1, t2) * 60);
			}
			if (t1 == PAWN && u1 == PAWN) return uint64_t(X.count1(PAWN) * 1081 + 1806 * 616);
			if (t2 == PAWN && u1 == PAWN) return uint64_t(X.count1(PAWN) * 2820 + 1806 * 812);
			if (u1 == PAWN) return uint64_t(X.count1(PAWN) * (t1 == t2 ? 1830 : 3660));
			if (t1 == PAWN) return uint64_t(X.count1(u1) * 1128);
			if (t2 == PAWN) return uint64_t(X.count1(u1) * 2880);
			return uint64_t(X.count1(u1) * (t1 == t2 ? 1830 : 3660));
		case TableClass::T41:
			if (w) return uint64_t(X.count3(t1, t2, t3));
			if (t1 == PAWN) return uint64_t(X.count3(NONE, NONE, NONE));
			if (t2 == PAWN) return uint64_t(X.count2(NONE, NONE) * 60);
			if (t3 == PAWN) return uint64_t(X.count1(NONE) * (t1 == t2 ? 1830 : 3660));
			if (t1 == t2 && t2 == t3) return 462ULL * 37820;
			if (t1 == t2 || t2 == t3) return 462ULL * 113460;
			return 462ULL * 226920;
		case TableClass::T33: {
			const bool wPawn = (t2 == PAWN), bPawn = (u2 == PAWN);
			if (w) {
				if (t1 == PAWN && u1 == PAWN) return uint64_t(X.count2(PAWN, PAWN) * 1035 + 1806 * 26488);
				if (wPawn && u1 == PAWN) return uint64_t(X.count2(t1, PAWN) * 1081 + X.count1(t1) * 616);
				if (wPawn && bPawn) return uint64_t(X.count2(t1, PAWN) * 2773 + X.count1(t1) * 798);
				if (wPawn) return uint64_t(X.count2(t1, PAWN) * (u1 == u2 ? 1770 : 3540));
				if (bPawn) return uint64_t(X.count2(t1, t2) * (u1 == PAWN ? 1128 : 2832));
				return uint64_t(X.count2(t1, t2) * (u1 == u2 ? 1770 : 3540));
			}
			if (wPawn && u1 == PAWN) return uint64_t(X.count2(PAWN, PAWN) * 2714 + 1806 * 35112);
			if (wPawn && bPawn) return uint64_t(X.count2(u1, PAWN) * 2773 + X.count1(u1) * 798);
			if (wPawn) return uint64_t(X.count2(u1, u2) * 2832);
			return uint64_t(X.count2(u1, u2) * (t1 == t2 ? 1770 : 3540));
		}
		case TableClass::T42:
			if (w) {
				if (u1 == PAWN && t1 == PAWN) return uint64_t(X.count3(PAWN, PAWN, PAWN) * 45 + 1806 * 13244);
				if (u1 == PAWN && t2 == PAWN) return uint64_t(X.count3(t1, PAWN, PAWN) * 46 + X.count1(t1) * 616);
				if (u1 == PAWN && t3 == PAWN) return uint64_t(X.count3(t1, t2, PAWN) * 47 + X.count2(t1, t2) * 14);
				if (u1 == PAWN) return uint64_t(X.count3(t1, t2, t3) * 48);
				return uint64_t(X.count3(t1, t2, t3) * 59);
			}
			if (u1 == PAWN) {
				const int64_t c = X.count1(PAWN);
				if (t1 == PAWN) return uint64_t(c * 16215 + 1806 * 13244);
				if (t2 == PAWN) return uint64_t(c * 63779 + 1806 * 35112);
				if (t3 == PAWN) return uint64_t(t1 == t2 ? c * 83190 + 1806 * 23142 : c * 166380 + 1806 * 46284);
				if (t1 == t2 && t2 == t3) return uint64_t(c * 35990);
				if (t1 == t2 || t2 == t3) return uint64_t(c * 107970);
				return uint64_t(c * 215940);
			}
			{
				const int64_t c = X.count1(u1);
				if (t1 == PAWN) return uint64_t(c * 17296);
				if (t2 == PAWN) return uint64_t(c * 66552);
				if (t3 == PAWN) return uint64_t(c * (t1 == t2 ? 84960 : 169920));
				if (t1 == t2 && t2 == t3) return uint64_t(c * 35990);
				if (t1 == t2 || t2 == t3) return uint64_t(c * 107970);
				return uint64_t(c * 215940);
			}
		}
		return 0;
	}

}
