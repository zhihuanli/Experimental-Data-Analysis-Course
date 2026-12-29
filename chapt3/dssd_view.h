#ifndef DSSD_VIEW_36_H
#define DSSD_VIEW_36_H
// 讲义只需加载此文件。配对、定门和读树在 dssd_multiplicity.h 中。
#include "dssd_multiplicity.h"
#include <TCanvas.h>
#include <TBox.h>
#include <TColor.h>
#include <TLatex.h>
#include <TLine.h>
#include <TMarker.h>

namespace d36 {
inline int ink() {
    return TColor::GetColor("#163750");
}

inline int red() {
    return TColor::GetColor("#cd2546");
}

inline int teal() {
    return TColor::GetColor("#007060");
}

inline int rust() {
    return TColor::GetColor("#b85b04");
}

inline void text(double x, double y, const TString &what, double h, int color,
                 int align = 22) {
    auto t = new TLatex(x, y, what);
    t->SetTextAlign(align);
    t->SetTextFont(42);
    t->SetTextSize(h);
    t->SetTextColor(color);
    t->SetNDC();
    t->Draw();
}

inline void line(double x, double y, double xx, double yy, int c, int style = 1,
                 int width = 2) {
    auto l = new TLine(x, y, xx, yy);
    l->SetLineColor(c);
    l->SetLineStyle(style);
    l->SetLineWidth(width);
    l->Draw();
}

inline void frame(double left, double bottom, double right, double top, int c,
                  int style = 1) {
    line(left, bottom, right, bottom, c, style);
    line(left, top, right, top, c, style);
    line(left, bottom, left, top, c, style);
    line(right, bottom, right, top, c, style);
}

// 示意图只表示条的位置关系，不改变选样。
struct Point {
    double x, y;
};
struct Map {
    std::vector<int> xs, ys; // 能量下标对应的局部列与行。
    std::vector<Point> dots;
    TString label;
    int looseX = -1, looseY = -1;
};
using Maps = std::vector<Map>;
inline Maps single() {
    return {{{1}, {1}, {{1, 1}}, "1X1Y"}};
}

inline Maps split(bool onY, bool adjacent = true) {
    int other = adjacent ? 2 : 3;
    Map primary = {{1}, {1, other}, {{1, 1}}, "single", -1, 1};
    Map sum = {{1}, {1, other}, {{1, 1.5}}, "sum"};
    if (!adjacent) primary.label = "separated";
    if (!onY) {
        std::swap(primary.xs, primary.ys);
        std::swap(primary.looseX, primary.looseY);
        std::swap(sum.xs, sum.ys);
        sum.dots = {{1.5, 1}};
    }
    if (!adjacent) return {primary};
    return {primary, sum};
}

inline Maps two(bool adjX, bool adjY, bool crossed = false) {
    // 相邻条相隔一格，分开的条在示意图上相隔三格。
    const int x = adjX ? 1 : 3;
    const int y = adjY ? 1 : 3;
    Map m = {{0, x}, {0, y}, {{0, 0}, {double(x), double(y)}}, "ordered"};
    if (crossed) {
        m.dots = {{0, double(y)}, {double(x), 0}};
        m.label = "crossed";
    }
    return {m};
}

inline Maps spare(bool onY) {
    Map m = {{0, 3}, {3, 0, 1}, {{0, 3}, {3, 0}}, "single + single", -1, 2};
    if (!onY) {
        std::swap(m.xs, m.ys);
        std::swap(m.looseX, m.looseY);
        for (auto &p : m.dots)
            std::swap(p.x, p.y);
    }
    return {m};
}

// i、j 是相邻组的两个下标，t 是另一面与组和对应的下标。
inline Maps group(bool onY, int i, int j, int t, bool pileup = false) {
    if (i < 0 || j > 2 || i >= j || t < 0 || t > 1)
        throw std::invalid_argument("group indices");
    int k = 3 - i - j;
    std::vector<int> g(3);
    g[i] = 0;
    g[j] = 1;
    g[k] = 3;
    Map m = {{0, 3}, g, {{3. * t, 0.5}, {3. * (1 - t), 3.}}, onY ? "Y sharing" : "X sharing"};
    if (pileup) {
        m.label = "common strip";
        m.dots = {{3. * t, 0}, {3. * t, 1}, {3. * (1 - t), 3.}};
    }
    if (!onY) {
        std::swap(m.xs, m.ys);
        for (auto &p : m.dots)
            std::swap(p.x, p.y);
    }
    return {m};
}

inline Maps three() {
    return {{{0, 2, 4}, {0, 2, 4}, {{0, 0}, {2, 2}, {4, 4}}, "3 particles"}};
}

inline Maps both() {
    return {{{3, 0, 1}, {3, 0, 1}, {{.5, 3}, {3, .5}}, "2 particles"}};
}

// 下方各函数负责网格、画布和门线。
inline void grid(const Map &m, double y0, double y1, double aspect) {
    // 同一组能量下标始终绘在同一格；相邻条求和的候选画在公共边界。
    int bins = std::max(*std::max_element(m.xs.begin(), m.xs.end()),
                        *std::max_element(m.ys.begin(), m.ys.end())) == 4
                   ? 5
                   : 4;
    double a = std::min(.66 / bins, (y1 - y0) / (bins + 2.) / aspect), b = a * aspect;
    double x0 = .555 - .5 * bins * a, top = .5 * (y0 + y1) + (.5 * bins - .21) * b;
    int paleX = TColor::GetColor("#b4dbf8"), paleY = TColor::GetColor("#ffdda8"),
        mix = TColor::GetColor("#b1d6cb"), gridc = TColor::GetColor("#a6bac7"),
        blue = TColor::GetColor("#095d9f"), gray = TColor::GetColor("#777d88"),
        unused = TColor::GetColor("#e6e8ec");
    auto index = [](const std::vector<int> &ids, int n) {
        auto it = std::find(ids.begin(), ids.end(), n);
        return it == ids.end() ? -1 : int(it - ids.begin());
    };
    for (int col = 0; col < bins; ++col)
        for (int row = 0; row < bins; ++row) {
            int x = index(m.xs, col), y = index(m.ys, row);
            int color = x < 0 ? (y < 0 ? 0 : paleY) : (y < 0 ? paleX : mix);
            if ((x >= 0 && x == m.looseX) || (y >= 0 && y == m.looseY)) color = unused;
            auto z = new TBox(x0 + col * a, top - (row + 1) * b, x0 + (col + 1) * a,
                              top - row * b);
            z->SetFillColor(color);
            z->SetLineColor(gridc);
            z->Draw();
        }
    for (int i = 0; i <= bins; ++i) {
        line(x0 + i * a, top, x0 + i * a, top - bins * b, gridc, 1, 1);
        line(x0, top - i * b, x0 + bins * a, top - i * b, gridc, 1, 1);
    }
    double u = std::min(.079, .52 * b / std::min(1., aspect));
    for (unsigned i = 0; i < m.xs.size(); ++i)
        text(x0 + (m.xs[i] + .5) * a, top + .48 * b, Form("X_{%d}", i), u,
             i == unsigned(m.looseX) ? gray : blue);
    for (unsigned i = 0; i < m.ys.size(); ++i)
        text(x0 - .54 * a, top - (m.ys[i] + .5) * b, Form("Y_{%d}", i), u,
             i == unsigned(m.looseY) ? gray : rust());
    for (unsigned i = 0; i < m.dots.size(); ++i) {
        auto q = m.dots[i];
        bool inter = (q.x != std::floor(q.x) || q.y != std::floor(q.y));
        double xx = x0 + (q.x + .5) * a, yy = top - (q.y + .5) * b;
        auto mark = new TMarker(xx, yy, inter ? 33 : 20);
        mark->SetMarkerColor(inter ? red() : ink());
        mark->SetMarkerSize(inter ? 2.8 : 2.25);
        mark->Draw();
        text(xx, yy, Form("%c", int('A' + i)), .77 * u, kWhite);
    }
    text(.52, top - (bins + .56) * b, m.label, .90 * u, ink());
}

inline TCanvas *canvas(TString name, const Maps &shapes, int height = 325) {
    auto c = new TCanvas("geom_" + name, name, 1050, height);
    auto pad = new TPad("grid_" + name, "geometry", 0, .003, .188, .996);
    pad->Draw();
    pad->cd();
    pad->Range(0, 0, 1, 1);
    pad->SetFillColor(0);
    double aspect = .188 * 1050 / (height * .993);
    if (shapes.size() == 2) {
        grid(shapes[0], .50, .997, aspect);
        grid(shapes[1], .003, .50, aspect);
    } else
        grid(shapes.at(0), .06, .94, aspect);
    c->cd();
    return c;
}

inline void panel(TCanvas *c, int i, int count) {
    c->cd();
    double w = .808 / count;
    auto pad = new TPad(Form("%s_plot%d", c->GetName(), i), "", .188 + w * i, .01,
                        .188 + w * (i + 1), .99);
    pad->SetLeftMargin(count == 3 ? .178 : .143);
    pad->SetRightMargin(count == 3 ? .155 : .137);
    pad->SetBottomMargin(.165);
    pad->SetTopMargin(.135);
    pad->SetLogz();
    pad->Draw();
    pad->cd();
}

inline void axes(TH2 *h, TString title, TString x, TString y) {
    h->SetStats(false);
    h->SetTitle("");
    h->SetMinimum(.95);
    h->GetXaxis()->SetTitle(x);
    h->GetYaxis()->SetTitle(y);
    for (auto ax : {h->GetXaxis(), h->GetYaxis()}) {
        ax->SetTitleSize(.049);
        ax->SetLabelSize(.042);
        ax->SetNdivisions(505);
        ax->CenterTitle(true);
    }
    h->GetXaxis()->SetTitleOffset(1.19);
    h->GetYaxis()->SetTitleOffset(1.47);
    h->GetZaxis()->SetLabelSize(.033);
    h->Draw("colz");
    text(.50, .943, title, .056, ink());
}

inline void range1(double w, double lo, double hi, int col, int style = 1) {
    line(-w, lo, -w, hi, col, style);
    line(w, lo, w, hi, col, style);
}

inline void box(double w = 15) {
    frame(-w, -w, w, w, red());
}

inline Maps yGroup(int i, int j, int t) {
    return group(true, i, j, t);
}

inline Maps xGroup(int i, int j, int t) {
    return group(false, i, j, t);
}

inline Maps either() {
    return {group(true, 0, 2, 0)[0], group(true, 0, 2, 0, true)[0]};
}

// B1 起，三片探测器共用同一套别名。以第 2 片为例，X0 对应 x2e[0]-25。
inline void detector(TTree *tree, int layer) {
    if (layer < 1 || layer > 3) throw std::invalid_argument("DSSD number");
    const int offset = layer == 3 ? 30 : 25;
    for (char side : {'x', 'y'}) {
        const char axis = side == 'x' ? 'X' : 'Y';
        const TString prefix = TString::Format("%c%d", side, layer);
        tree->SetAlias(Form("N%c", axis), prefix + "hit");
        tree->SetAlias(Form("G%c", axis), prefix + "m");
        for (int i = 0; i < 3; ++i) {
            const TString strip = TString::Format("[%d]", i);
            const TString energy = "(" + prefix + "e" + strip + Form("-%d)", offset);
            tree->SetAlias(Form("%c%d", axis, i), energy);
            tree->SetAlias(Form("I%c%d", axis, i), prefix + strip);
        }
    }
    tree->SetAlias("totalGate", Form("cutd%desc", layer));
}

inline TString latex(TString s) {
    for (auto var : {"X", "Y"})
        for (int i = 0; i < 3; ++i)
            s.ReplaceAll(TString::Format("%s%d", var, i), TString::Format("%s_{%d}", var, i));
    s.ReplaceAll("*", "#times");
    return s;
}

enum Display { Reference, WeakY, WeakX, Pair, CheckLoss, Plain, DiagonalY, DiagonalX };
// 同一套门线用于原生 Draw 和 compare。这里只画线，不筛选事例。
inline void drawGuides(Display how, int layer, double w, double xmax, double ymax,
                       const dssd36::Band *gates) {
    if (how == Reference) {
        range1(w, 0, ymax, red());
        if (layer == 2) range1(75 + w, 0, ymax, rust(), 2);
    } else if (how == WeakY || how == WeakX || how == DiagonalY || how == DiagonalX) {
        double dir = (how == WeakY || how == DiagonalY) ? 1 : -1;
        line(0, -w, xmax, -w, red());
        line(0, w, xmax, w, red());
        if (how == WeakY || how == WeakX) {
            auto band = gates ? (*gates)[layer - 1] : dssd36::Window{-w, w};
            double qmin = layer == 3 ? 70 : 75;
            for (double k : {band.lo, band.hi})
                line(qmin, k + dir * qmin, xmax, k + dir * xmax, teal());
            line(qmin, band.lo + dir * qmin, qmin, band.hi + dir * qmin, teal());
        }
    } else {
        if (how == CheckLoss && layer == 2) {
            for (double s : {-1., 1.}) {
                frame(s * w, -w, s * (75 + w), w, rust(), 2);
                frame(-w, s * w, w, s * (75 + w), rust(), 2);
            }
        }
        if (gates) {
            auto band = (*gates)[layer - 1];
            frame(band.lo, -w, band.hi, w, teal());
        } else if (how != Plain)
            box(w);
    }
}

// A1–A5 先用 ROOT 命令填好第 2–4 格。第 1 格保留给几何示意。
inline void annotate(TCanvas *c, const dssd36::Band *gates = nullptr) {
    if (!c) throw std::invalid_argument("missing canvas");
    TString id = c->GetName();
    if (id.Length() != 2 || id[0] != 'A' || id[1] < '1' || id[1] > '5')
        throw std::invalid_argument("expected A1 to A5");
    const bool y = id == "A2" || id == "A4", adjacent = id == "A2" || id == "A3";
    if (adjacent && !gates) throw std::invalid_argument("missing sharing windows");
    const auto shapes = id == "A1" ? single() : split(y, adjacent);
    const auto mode = id == "A1" ? Reference
                      : y        ? (adjacent ? WeakY : DiagonalY)
                                 : (adjacent ? WeakX : DiagonalX);
    auto geo = static_cast<TPad *>(c->cd(1));
    if (!geo) throw std::runtime_error("expected four pads");
    geo->SetPad(0, .003, .188, .996);
    geo->Range(0, 0, 1, 1);
    geo->SetFillColor(0);
    double aspect = .188 * c->GetWw() / (.993 * std::max(1, int(c->GetWh())));
    if (shapes.size() == 2) {
        grid(shapes[0], .50, .997, aspect);
        grid(shapes[1], .003, .50, aspect);
    } else
        grid(shapes[0], .06, .94, aspect);
    for (int i = 1; i <= 3; ++i) {
        auto pad = static_cast<TPad *>(c->cd(i + 1));
        if (!pad) throw std::runtime_error("expected three spectra");
        const double w = .808 / 3;
        pad->SetPad(.188 + w * (i - 1), .01, .188 + w * i, .99);
        pad->SetLeftMargin(.178);
        pad->SetRightMargin(.155);
        pad->SetBottomMargin(.165);
        pad->SetTopMargin(.135);
        pad->SetLogz();
        auto h = dynamic_cast<TH2 *>(
            pad->GetListOfPrimitives()->FindObject(Form("h_%s_%d", id.Data(), i)));
        if (!h) throw std::runtime_error("expected h_A#_1, h_A#_2 and h_A#_3");
        TString xlab = id == "A1" ? "X0-Y0"
                       : y        ? "Y1"
                                  : "X1",
                ylab = id == "A1" ? "X0" : "X0-Y0";
        axes(h, id + Form("  /  DSSD%d", i), latex(xlab), latex(ylab));
        drawGuides(mode, i, 15, h->GetXaxis()->GetXmax(), h->GetYaxis()->GetXmax(), gates);
        pad->Modified();
    }
    c->cd();
    c->Modified();
    c->Draw();
}

// 只指定直方图的范围和分箱。
inline TH2D *spectrum(TString id, Display mode) {
    TString name = "h_" + id;
    if (mode == Reference) return new TH2D(name, "", 200, -100, 100, 160, 0, 8000);
    if (mode == WeakY || mode == DiagonalY)
        return new TH2D(name, "", 225, 0, 450, 310, -100, 520);
    if (mode == WeakX || mode == DiagonalX)
        return new TH2D(name, "", 225, 0, 450, 310, -520, 100);
    return new TH2D(name, "", 200, -100, 100, 200, -100, 100);
}

inline void drawOne(TTree *tree, TString id, TString x, TString y, TString selection,
                    Display mode, int layer, TString title, double w = 15,
                    const dssd36::Band *gates = nullptr) {
    auto h = spectrum(id, mode);
    TString expression = y + ":" + x + ">>" + h->GetName();
    // 只用 selection 选事例。goff 先填谱，暂不显示。
    if (tree->Draw(expression, selection, "goff") < 0)
        throw std::runtime_error("invalid Draw expression");
    h->SetDirectory(nullptr);
    axes(h, title, latex(x), latex(y)); // 用 colz 显示已填好的谱
    drawGuides(mode, layer, w, h->GetXaxis()->GetXmax(), h->GetYaxis()->GetXmax(), gates);
}

inline void compare(TTree *tree, TString id, const Maps &geometry, TString x, TString y,
                    TString selection, Display mode = Pair,
                    const dssd36::Band *gates = nullptr, double w = 15) {
    auto c = canvas(id, geometry, geometry.size() > 1 ? 362 : 307);
    for (int layer = 1; layer <= 3; ++layer) {
        detector(tree, layer);  // 将别名指向本片探测器
        panel(c, layer - 1, 3); // 选择右侧三幅谱中的一幅
        TString name = id + Form("_%d", layer);
        TString title = id + Form("  /  DSSD%d", layer);
        drawOne(tree, name, x, y, selection, mode, layer, title, w, gates);
    }
    detector(tree, 2); // 还原后续单片练习使用的别名
    c->cd();
    c->Draw();
}

// 三个差值两两组合，每一幅都是同一批事例。
inline void projections(TTree *tr, int layer, const TString &selection,
                        std::vector<TString> r) {
    detector(tr, layer);
    TString id = TString::Format("E1_%d", layer);
    auto c = canvas(id, three());
    if (r.size() != 3) throw std::invalid_argument("three residuals required");
    int s = 0;
    for (int i = 0; i < 3; ++i)
        for (int j = i + 1; j < 3; ++j) {
            panel(c, s, 3);
            drawOne(tr, id + Form("_%d", s), r[i], r[j], selection, Pair, layer,
                    Form("E1  /  DSSD%d", layer));
            ++s;
        }
    detector(tr, 2);
    c->cd();
    c->Draw();
}

// L1、L2 只画检验样本。左图为强条差，右图为计入弱条后的差值。
inline void weakTrial(const dssd36::RawTrial &a, bool onY, TString id, double w = 15) {
    auto c = canvas(id, split(onY), 360);
    const int s = onY ? 1 : -1;
    auto h = new TH2D(id + "_d", "", 100, 0, 100, 200, -100, 100);
    auto r = new TH2D(id + "_r", "", 100, 0, 100, 200, -100, 100);
    for (auto item : a.samples)
        if (item.test) {
            h->Fill(item.q, s * item.u);
            if (item.u > w) r->Fill(item.q, s * (item.u - item.q + a.shift));
        }
    h->SetDirectory(nullptr);
    r->SetDirectory(nullptr);
    auto name = onY ? "q  (Y)" : "q  (X)";
    panel(c, 0, 2);
    axes(h, id + "  /  DSSD2", name, "d = X_{0} - Y_{0}");
    for (double y : {-w, w})
        line(0, y, 100, y, red());
    for (double y : {-a.half, a.half}) {
        double q0 = std::max(0., w + a.shift - y);
        line(q0, s * w, 100, s * (100 - a.shift + y), teal());
    }
    line(80, -100, 80, 100, ink(), 3, 1);
    panel(c, 1, 2);
    auto expr = onY ? TString::Format("d - (q - %.0f)", a.shift)
                    : TString::Format("d + (q - %.0f)", a.shift);
    axes(r, TString::Format("%s  /  %s", id.Data(), onY ? "d > 15" : "d < -15"), name, expr);
    for (double y : {-a.half, a.half})
        line(0, y, 100, y, teal());
    line(80, -100, 80, 100, ink(), 3, 1);
    c->cd();
    c->Draw();
}

inline void candidateView(TH2 *before, TH2 *unique, double w = 15) {
    if (!before || !unique) throw std::runtime_error("missing comparison spectra");
    auto c = canvas("R1", {yGroup(1, 2, 0).front(), yGroup(1, 2, 1).front()}, 360);
    for (int i = 0; i < 2; ++i) {
        panel(c, i, 2);
        axes(i ? unique : before, i ? "R1  /  unique" : "R1  /  all combinations", "r_{g}",
             "r_{s}");
        box(w);
    }
    c->cd();
    c->Draw();
}
} // namespace d36
#endif
