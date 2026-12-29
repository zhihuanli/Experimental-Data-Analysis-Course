#ifndef DSSD_MULTIPLICITY_36_H
#define DSSD_MULTIPLICITY_36_H
// 第 3.6 节。classify 的输入已逐条修正 offset，并按幅度降序排列。
// 独立单条用对称门。相邻条之和可以使用分探测器、分拓扑的实测门。
#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <vector>
#include <TTreeReader.h>
#include <TTreeReaderArray.h>
#include <TH2.h>

namespace dssd36 {
struct Window {
    double lo = -15, hi = 15;
    bool contains(double r) const { return lo <= r && r <= hi; }
};
using Band = std::array<Window, 3>;
using Gates = std::array<Band, 34>;
struct Side {
    int n = 0;
    int id[3] = {};
    double e[3] = {};
    bool adjacent(int i, int j) const { return std::abs(id[i] - id[j]) == 1; }
};
// 下标掩码 1、2、4 表示单条，3、5、6 表示两条之和。条号须回查 id。
struct Pair {
    int xmask, ymask;
    double r;
};
using Solution = std::vector<Pair>;
struct Result {
    std::vector<Solution> single, shared;
    int used() const { return !single.empty() ? int(single.size()) : int(shared.size()); }
    bool usesSum() const { return single.empty() && !shared.empty(); }
};

// 仅用于矩形 DSSD 的练习。每个解中每条最多使用一次。
// 返回同一级的全部可行解，优先采用单条解，保留求和解作重叠检查。
inline Result classify(const Side &x, const Side &y, double w, TH2 *groupPlot = nullptr,
                       const Window *sumBand = nullptr) {
    if (!(w > 0) || !std::isfinite(w))
        throw std::invalid_argument("positive half width required");
    for (const Side *s : {&x, &y}) {
        if (s->n < 1 || s->n > 3) throw std::invalid_argument("side size must be 1..3");
        for (int i = 0; i < s->n; ++i) {
            if (!std::isfinite(s->e[i]) || (i && s->e[i] > s->e[i - 1]))
                throw std::invalid_argument("expected finite descending amplitudes");
            for (int j = 0; j < i; ++j)
                if (s->id[i] == s->id[j]) throw std::invalid_argument("duplicate strip");
        }
    }
    Result out;
    auto ok = [w](double r) { return std::abs(r) <= w; };
    auto sumOK = [&](double r) { return sumBand ? sumBand->contains(r) : ok(r); };
    if (x.n == y.n) { // 11, 22, 33。恒等排列在前，后续为替代位置。
        int p[] = {0, 1, 2};
        do {
            Solution s;
            for (int i = 0; i < x.n; ++i) {
                double r = x.e[i] - y.e[p[i]];
                if (!ok(r)) break;
                s.push_back({1 << i, 1 << p[i], r});
            }
            if (int(s.size()) == x.n) out.single.push_back(s);
        } while (std::next_permutation(p, p + x.n));
        return out;
    }
    const bool moreY = y.n > x.n;
    const Side &a = moreY ? x : y, &b = moreY ? y : x;
    // a 是条数较少的一面。输出一律用 X−Y，交换两面的同时反转符号。
    auto pair = [&](int i, int mask, double sum) {
        return moreY ? Pair{1 << i, mask, a.e[i] - sum} : Pair{mask, 1 << i, sum - a.e[i]};
    };
    // 12、21 分别检查强条和两条之和，允许两种解释重叠。
    if (a.n == 1 && b.n == 2 && b.adjacent(0, 1)) {
        auto main = pair(0, 1, b.e[0]), both = pair(0, 3, b.e[0] + b.e[1]);
        if (ok(main.r)) out.single.push_back({main});
        if (sumOK(both.r)) out.shared.push_back({both});
    }
    if (a.n != 2 || b.n != 3) return out;
    // 先查两组独立单条，每个子集先顺序再交换。余条不参与该解。
    for (int reverse = 0; reverse <= 1; ++reverse)
        for (int u = 0; u < 3; ++u)
            for (int v = u + 1; v < 3; ++v) {
                int i = reverse ? v : u, j = reverse ? u : v;
                Pair p = pair(0, 1 << i, b.e[i]), q = pair(1, 1 << j, b.e[j]);
                if (ok(p.r) && ok(q.r)) out.single.push_back({p, q});
            }
    // 所有相邻条组合都评估以核对重叠。计数时只有单条匹配失败才使用求和解。
    for (int i = 0; i < 3; ++i)
        for (int j = i + 1; j < 3; ++j) {
            if (!b.adjacent(i, j)) continue;
            int k = 3 - i - j;
            for (int t = 0; t < 2; ++t) {
                Pair p = pair(t, (1 << i) | (1 << j), b.e[i] + b.e[j]),
                     q = pair(1 - t, 1 << k, b.e[k]);
                if (out.single.empty() && groupPlot) groupPlot->Fill(p.r, q.r);
                if (sumOK(p.r) && ok(q.r)) out.shared.push_back({p, q});
            }
        }
    return out;
}

// 每个事例只归入 direct、sum、none 中的一类。
struct Counts {
    long long tested = 0, direct = 0, sum = 0, none = 0, overlap = 0, multi = 0;
    void add(const Result &a) {
        ++tested;
        if (!a.single.empty())
            ++direct;
        else if (a.usesSum())
            ++sum;
        else
            ++none;
        if (!a.single.empty() && !a.shared.empty()) ++overlap;
        if (a.used() > 1) ++multi;
    }
};

// 只读 DSSD2。超出教学分类范围的事例单独计数，保留源树及原多重性。
inline void study(TTree *tree, double w, TH2 *p23 = nullptr, TH2 *p32 = nullptr,
                  const Gates *gates = nullptr) {
    if (!tree) throw std::invalid_argument("missing tree");
    TTreeReader r(tree);
    TTreeReaderValue<int> nx(r, "x2hit"), ny(r, "y2hit");
    TTreeReaderArray<int> ix(r, "x2"), iy(r, "y2");
    TTreeReaderArray<double> ex(r, "x2e"), ey(r, "y2e");
    std::array<Counts, 34> cnt{};
    long long skipped = 0, all = 0;
    if (p23) p23->Reset();
    if (p32) p32->Reset();
    while (r.Next()) {
        ++all;
        if (*nx < 1 || *nx > 3 || *ny < 1 || *ny > 3 || std::abs(*nx - *ny) > 1) {
            ++skipped;
            continue;
        }
        Side x, y;
        x.n = *nx;
        y.n = *ny;
        for (int i = 0; i < x.n; ++i) {
            x.id[i] = ix[i];
            x.e[i] = ex[i] - 25.;
        }
        for (int i = 0; i < y.n; ++i) {
            y.id[i] = iy[i];
            y.e[i] = ey[i] - 25.;
        }
        int z = 10 * x.n + y.n;
        if ((z == 12 && !y.adjacent(0, 1)) || (z == 21 && !x.adjacent(0, 1))) {
            ++skipped;
            continue;
        }
        const auto *band = gates ? &(*gates)[z][1] : nullptr;
        cnt[z].add(classify(x, y, w, z == 23 ? p23 : z == 32 ? p32 : nullptr, band));
    }
    if (all != tree->GetEntries()) throw std::runtime_error("incomplete read");
    std::cout << "XY  tested  single  sum  none  multi  overlap\n";
    long long total = skipped;
    for (int z : {11, 12, 21, 22, 23, 32, 33}) {
        const auto &c = cnt[z];
        if (c.tested != c.direct + c.sum + c.none) throw std::runtime_error("row mismatch");
        total += c.tested;
        std::cout << z << "  " << c.tested << "  " << c.direct << "  " << c.sum << "  "
                  << c.none << "  " << c.multi << "  " << c.overlap << "\n";
    }
    if (total != all) throw std::runtime_error("entry mismatch");
    std::cout << "outside exercise = " << skipped << ", total = " << total << "\n";
}

// 用中位数和绝对偏差中位数估计峰的中心与宽度。
inline double median(std::vector<double> a) {
    if (a.empty()) throw std::runtime_error("empty reference band");
    auto m = a.begin() + a.size() / 2;
    std::nth_element(a.begin(), m, a.end());
    return a.size() % 2 ? *m : 0.5 * (*m + *std::max_element(a.begin(), m));
}

struct Scale {
    double center, width;
};
inline Scale robust(std::vector<double> a) {
    double m = median(a);
    for (auto &v : a)
        v = std::abs(v - m);
    return {m, 1.4826 * median(a)};
}

struct Reference {
    std::vector<double> train, check;
    void fill(long long entry, double z, double span) {
        if (entry % 2)
            check.push_back(z);
        else if (std::abs(z) <= span)
            train.push_back(z);
    }
};
// 以条目奇偶分开定门和核对。23、32 按候选组合统计，study 按输入事例去重。
inline Gates estimate(TTree *tr, double w = 15, double span = 60) {
    if (!tr || !(span > w && w > 0)) throw std::invalid_argument("training window");
    Gates out{};
    std::cout
        << "DSSD  XY     median    1.4826*MAD     [low, high]   odd N     old     new\n";
    for (int det = 1; det <= 3; ++det) {
        TTreeReader rd(tr);
        TTreeReaderValue<int> nx(rd, Form("x%dhit", det)), ny(rd, Form("y%dhit", det));
        TTreeReaderArray<int> ix(rd, Form("x%d", det)), iy(rd, Form("y%d", det));
        TTreeReaderArray<double> ex(rd, Form("x%de", det)), ey(rd, Form("y%de", det));
        std::array<Reference, 34> list;
        long long read = 0;
        const double offset = det == 3 ? 30 : 25;
        while (rd.Next()) {
            ++read;
            if (*nx < 1 || *ny < 1 || *nx > 3 || *ny > 3 || std::abs(*nx - *ny) != 1)
                continue;
            const int code = 10 * (*nx) + (*ny);
            Side x, y;
            x.n = *nx;
            y.n = *ny;
            for (int i = 0; i < x.n; i++) {
                x.id[i] = ix[i];
                x.e[i] = ex[i] - offset;
            }
            for (int i = 0; i < y.n; i++) {
                y.id[i] = iy[i];
                y.e[i] = ey[i] - offset;
            }
            if (!classify(x, y, w).single.empty()) continue;
            const bool moreY = (*ny > *nx);
            const auto &small = moreY ? x : y, &large = moreY ? y : x;
            for (int i = 0; i < large.n; ++i)
                for (int j = i + 1; j < large.n; ++j) {
                    if (!large.adjacent(i, j)) continue;
                    for (int t = 0; t < small.n; ++t) {
                        if (small.n == 2 && std::abs(small.e[1 - t] - large.e[3 - i - j]) > w)
                            continue;
                        double z = small.e[t] - (large.e[i] + large.e[j]);
                        list[code].fill(rd.GetCurrentEntry(), moreY ? z : -z, span);
                    }
                }
        }
        if (read != tr->GetEntries()) throw std::runtime_error("incomplete input");
        for (int code : {12, 21, 23, 32}) {
            auto &a = list[code];
            auto s = robust(a.train);
            Window g{5 * std::floor(std::min(-w, s.center - 3 * s.width) / 5),
                     5 * std::ceil(std::max(w, s.center + 3 * s.width) / 5)};
            out[code][det - 1] = g;
            int oldN = 0, newN = 0;
            for (double z : a.check) {
                oldN += std::abs(z) <= w;
                newN += g.contains(z);
            }
            std::cout << Form("%3d   %2d    %7.2f   %7.2f       [%3.0f,%3.0f]  %7d  %7d %7d",
                              det, code, s.center, s.width, g.lo, g.hi, int(a.check.size()),
                              oldN, newN)
                      << "\n";
        }
    }
    return out;
}

// 逐条数组独立分析。恰有两面各一条达到门限，仅一面另有一个正读数且与强条相邻。
struct RawTrial {
    struct Item {
        double q, u;
        bool test;
    };
    std::vector<Item> samples;
    double shift = 0, half = 0;
    void setWindow(double anchor, double w) {
        std::vector<double> a;
        for (auto v : samples)
            if (!v.test && v.q >= anchor) a.push_back(v.q - v.u);
        // 偶数条目定门，奇数条目检验。
        auto s = robust(a);
        shift = 5 * std::round(s.center / 5);
        half = 5 * std::ceil(3 * s.width / 5);
        long long main = 0, group = 0, overlap = 0, remaining = 0, valid = 0, in = 0;
        for (auto v : samples)
            if (v.test) {
                bool use = std::abs(v.u) <= w, sum = std::abs(v.u - v.q + shift) <= half;
                if (v.q >= anchor) {
                    ++valid;
                    if (sum) ++in;
                }
                if (use)
                    ++main;
                else if (v.u > w && sum)
                    ++group;
                else
                    ++remaining;
                if (use && sum) ++overlap;
            }
        std::cout << Form("%5d %6.2f %6.2f  %3.0f  %3.0f   %4lld   %4lld   %4lld   %4lld     "
                          "%lld/%lld",
                          int(a.size()), s.center, s.width, shift, half, main, group,
                          remaining, overlap, in, valid)
                  << "\n";
    }
};
inline std::array<RawTrial, 2> neighbours(TTree *t, double threshold, double anchor,
                                          double w) {
    if (!t || !(threshold > anchor && anchor > 0 && w > 0))
        throw std::invalid_argument("strip threshold");
    TTreeReader r(t);
    TTreeReaderArray<double> ax(r, "d2x"), ay(r, "d2y");
    std::array<RawTrial, 2> out;
    long long entries = 0;
    while (r.Next()) {
        long long id = entries++;
        int ix = -1, iy = -1, index = -1, extra = -1, n = 0;
        double x = 0, y = 0, q = 0;
        if (ax.GetSize() != 32 || ay.GetSize() != 32)
            throw std::runtime_error("expected 32 strips");
        for (int i = 0; i < 32 && n <= 3; ++i) {
            if (ax[i] > 0) {
                ++n;
                if (ax[i] >= threshold) {
                    ix = i;
                    x = ax[i];
                } else {
                    index = i;
                    extra = 1;
                    q = ax[i];
                }
            }
            if (ay[i] > 0) {
                ++n;
                if (ay[i] >= threshold) {
                    iy = i;
                    y = ay[i];
                } else {
                    index = i;
                    extra = 0;
                    q = ay[i];
                }
            }
        }
        // extra 为 0 表示弱条在 Y 面，为 1 表示弱条在 X 面。
        if (n != 3 || ix < 0 || iy < 0 || extra < 0) continue;
        if (std::abs((extra ? ix : iy) - index) != 1) continue;
        out[extra].samples.push_back({q, extra ? y - x : x - y, id % 2 == 1});
    }
    if (entries != t->GetEntries()) throw std::runtime_error("incomplete strips");
    std::cout
        << "   train    m      s    b    W   main    sum   none   both     test q>=anchor\n";
    for (int k = 0; k < 2; ++k) {
        std::cout << (k ? "X  " : "Y  ");
        out[k].setWindow(anchor, w);
    }
    return out;
}
} // namespace dssd36
#endif
