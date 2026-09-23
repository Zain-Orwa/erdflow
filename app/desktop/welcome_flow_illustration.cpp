// ERDFlow — settled work. Do not change, replace or re-style anything here to
// suit something new you have been asked to build. If what you are building
// genuinely contradicts what is here, stop and ask Zain, who owns this project:
// say what you want to change, what the application will LOOK like afterwards,
// and whether it is a gain or a loss. He decides. Fixing a real defect is not
// covered by this — fix it and say what was wrong. Full rule: CLAUDE.md.
#include "app/desktop/welcome_flow_illustration.hpp"

#include <QFontMetricsF>
#include <QHideEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QRadialGradient>
#include <QShowEvent>

#include <algorithm>
#include <cmath>

namespace erdflow::desktop {
namespace {
// The drawing is authored at this size and painted into whatever it is given,
// so its proportions hold at any scale. The figures come from the canonical
// reference; a card is placed by its centre so that drifting it later moves it
// about that centre rather than about a corner.
constexpr double stage_width = 520;
constexpr double stage_height = 280;
constexpr double card_width = 92;
constexpr double card_height = 84;

// One full drift loop, and how often the clock ticks to draw it. Forty
// milliseconds matches the cadence Notice already polls at, which is smooth
// enough to look continuous and cheap enough to leave running behind a screen
// nobody is looking at.
constexpr int hero_loop_ms = 12000;
constexpr int hero_tick_ms = 40;
// How much the connector's ink and the database's girth breathe, as a
// fraction of their resting value. Small enough that either is a mood rather
// than a message -- the specification calls for a pulse, not a flicker.
constexpr double connector_pulse_amount = 0.06;
constexpr double connector_pulse_cycles = 2.0;
constexpr double breathe_amount = 0.018;
constexpr double breathe_cycles = 1.0;

// Where the three cards sit, as fractions of the stage. Three positions rather
// than a computed ring: a ring of three is a triangle, and a triangle placed
// by hand sits better against a rectangle than one placed by arithmetic.
const std::array<QPointF, 3>& resting_places() {
    static const std::array<QPointF, 3> places{
        QPointF(0.19, 0.34), QPointF(0.81, 0.30), QPointF(0.22, 0.76)};
    return places;
}
} // namespace

WelcomeFlowIllustration::WelcomeFlowIllustration(QWidget* parent) : QWidget(parent) {
    setObjectName("welcomeFlow");
    setMinimumSize(300, 162);
    // Mouse tracking, not transparency: a card now needs to know when the
    // pointer is over it so it alone can stop drifting, which means this
    // widget must receive the moves rather than pass them through.
    setMouseTracking(true);
    asked_the_platform_ = true;
    moving_ = !platform_prefers_stillness();
    clock_ = new QTimer(this);
    clock_->setInterval(hero_tick_ms);
    connect(clock_, &QTimer::timeout, this, [this] {
        const double step = static_cast<double>(hero_tick_ms) / hero_loop_ms;
        turned_ = std::fmod(turned_ + step, 1.0);
        for (std::size_t i = 0; i < turns_.size(); ++i) {
            // The card under the pointer keeps the place it has reached
            // rather than being told where it would be: picking the pointer
            // back up must not make it jump.
            if (static_cast<int>(i) == under_pointer_) continue;
            turns_[i] = std::fmod(turns_[i] + step, 1.0);
        }
        update();
    });
    show_items({});
}

bool WelcomeFlowIllustration::platform_prefers_stillness() {
    // No Qt version this project builds against exposes one cross-platform
    // "prefers reduced motion" hint -- macOS, Windows and Linux each keep the
    // setting differently, and reading it natively is a platform call this
    // project has no seam for yet. Until one is wired in behind it, this
    // environment variable is that seam: a person, a test, or later a native
    // query all say the same thing through it.
    const auto asked = qgetenv("ERDFLOW_REDUCED_MOTION");
    return asked == "1" || asked.toLower() == "true";
}

void WelcomeFlowIllustration::set_moving(bool on) {
    if (moving_ == on) return;
    moving_ = on;
    if (moving_) {
        if (isVisible()) clock_->start();
    } else {
        clock_->stop();
        // Turning motion off is turning it fully off: the layout settles back
        // to where everything rests rather than freezing mid-drift, so a
        // still screenshot of it and a moving one never disagree about where
        // anything belongs.
        update();
    }
}

void WelcomeFlowIllustration::showEvent(QShowEvent* event) {
    QWidget::showEvent(event);
    if (moving_ && !clock_->isActive()) clock_->start();
}

void WelcomeFlowIllustration::hideEvent(QHideEvent* event) {
    QWidget::hideEvent(event);
    clock_->stop();
}

void WelcomeFlowIllustration::mouseMoveEvent(QMouseEvent* event) {
    QWidget::mouseMoveEvent(event);
    const auto stage = stage_of();
    if (stage.width() <= 0) return;
    const auto scale = stage.width() / stage_width;
    const auto& places = resting_places();
    int found = -1;
    for (std::size_t i = 0; i < items_.size(); ++i) {
        if (!items_[i].visible) continue;
        const auto at = places[i % places.size()];
        const auto drift = drift_of(i, scale);
        const QSizeF size(card_width * scale, card_height * scale);
        const QRectF where(stage.left() + stage.width() * at.x() - size.width() / 2 + drift.x(),
                           stage.top() + stage.height() * at.y() - size.height() / 2 + drift.y(),
                           size.width(), size.height());
        if (where.contains(event->position())) {
            found = static_cast<int>(i);
            break;
        }
    }
    under_pointer_ = found;
}

void WelcomeFlowIllustration::leaveEvent(QEvent* event) {
    QWidget::leaveEvent(event);
    under_pointer_ = -1;
}

QRectF WelcomeFlowIllustration::stage_of() const {
    const auto scale = std::min(width() / stage_width, height() / stage_height);
    const QSizeF taken(stage_width * scale, stage_height * scale);
    return {(width() - taken.width()) / 2, (height() - taken.height()) / 2,
            taken.width(), taken.height()};
}

QPointF WelcomeFlowIllustration::drift_of(std::size_t which, double scale) const {
    if (!moving_ || which >= turns_.size()) return {0.0, 0.0};
    const auto& item = items_[which];
    const auto angle = turns_[which] * 2.0 * M_PI;
    return {item.orbit_radius_x * scale * std::cos(angle),
            item.orbit_radius_y * scale * std::sin(angle)};
}

QSize WelcomeFlowIllustration::sizeHint() const {
    return {static_cast<int>(stage_width * 0.82), static_cast<int>(stage_height * 0.82)};
}

std::vector<HeroOrbitItem> WelcomeFlowIllustration::product_cards(const Tokens& t) {
    return {
        {"conceptual", HeroIcon::Conceptual, "Conceptual", {}, t.primary, true, 0.00, 4, 3},
        {"relational", HeroIcon::Relational, "Relational", {}, t.primary, true, 0.33, 4, 3},
        {"sql", HeroIcon::Sql, "SQL", {}, t.gold, true, 0.66, 4, 3},
    };
}

std::vector<HeroOrbitItem> WelcomeFlowIllustration::marketing_cards(const Tokens& t) {
    // The same drawing saying something else. Proof that the component is a
    // component: nothing about the three positions, the database or the
    // connectors knows what the cards are called.
    return {
        {"design", HeroIcon::Conceptual, "Design", {}, t.primary, true, 0.00, 4, 3},
        {"convert", HeroIcon::Relational, "Convert", {}, t.primary, true, 0.33, 4, 3},
        {"generate", HeroIcon::Sql, "Generate", {}, t.gold, true, 0.66, 4, 3},
    };
}

void WelcomeFlowIllustration::show_items(std::vector<HeroOrbitItem> items) {
    items_ = items.empty() ? product_cards(tokens(theme_)) : std::move(items);
    // Each card keeps its own place in the loop, starting at the phase it was
    // given so three identical cards do not drift in lockstep.
    turns_.clear();
    turns_.reserve(items_.size());
    for (const auto& item : items_) turns_.push_back(item.orbit_phase);
    under_pointer_ = -1;
    update();
}

void WelcomeFlowIllustration::wear(ThemeId id) {
    const bool was_product = items_.size() == 3 && !items_.empty() && items_.front().id == "conceptual";
    theme_ = id;
    // A caller's own cards keep the accents that caller chose; the ready-made
    // set follows the theme, because it is the product's own and the product
    // is what changed.
    if (was_product) items_ = product_cards(tokens(id));
    update();
}

void WelcomeFlowIllustration::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    // The stage keeps the authored proportions inside whatever room there is,
    // centred, so the drawing is never stretched out of shape.
    const auto stage = stage_of();
    const auto scale = stage.width() / stage_width;

    draw_glow(painter, stage);
    draw_base(painter, stage);
    draw_connectors(painter, stage);
    draw_database(painter, stage);

    const auto& places = resting_places();
    for (std::size_t i = 0; i < items_.size(); ++i) {
        if (!items_[i].visible) continue;
        const auto at = places[i % places.size()];
        const auto drift = drift_of(i, scale);
        const QSizeF size(card_width * scale, card_height * scale);
        const QRectF where(stage.left() + stage.width() * at.x() - size.width() / 2 + drift.x(),
                           stage.top() + stage.height() * at.y() - size.height() / 2 + drift.y(),
                           size.width(), size.height());
        draw_card(painter, items_[i], where);
    }
}

void WelcomeFlowIllustration::draw_glow(QPainter& painter, const QRectF& stage) const {
    const auto& t = tokens(theme_);
    QRadialGradient glow(stage.center(), stage.width() * 0.46);
    glow.setColorAt(0.0, t.primary_soft);
    auto edge = t.surface;
    edge.setAlpha(0);
    glow.setColorAt(1.0, edge);
    painter.setPen(Qt::NoPen);
    painter.setBrush(glow);
    painter.drawEllipse(stage.center(), stage.width() * 0.44, stage.height() * 0.44);
}

void WelcomeFlowIllustration::draw_base(QPainter& painter, const QRectF& stage) const {
    const auto& t = tokens(theme_);
    // The platform the database stands on: a flat diamond with a thickness
    // under it, which is enough to say "on top of" without a shadow.
    const auto middle = stage.center();
    const auto wide = stage.width() * 0.115;
    const auto tall = stage.height() * 0.10;
    const auto top = middle.y() + stage.height() * 0.02;
    QPolygonF face;
    face << QPointF(middle.x() - wide, top) << QPointF(middle.x(), top - tall)
         << QPointF(middle.x() + wide, top) << QPointF(middle.x(), top + tall);
    painter.setPen(Qt::NoPen);
    painter.setBrush(t.primary_soft);
    painter.drawPolygon(face);
    QPolygonF side;
    const auto deep = stage.height() * 0.075;
    side << QPointF(middle.x() - wide, top) << QPointF(middle.x(), top + tall)
         << QPointF(middle.x() + wide, top) << QPointF(middle.x() + wide, top + deep)
         << QPointF(middle.x(), top + tall + deep) << QPointF(middle.x() - wide, top + deep);
    auto deeper = t.primary_soft;
    deeper = QColor(std::max(0, deeper.red() - 26), std::max(0, deeper.green() - 14), deeper.blue());
    painter.setBrush(deeper);
    painter.drawPolygon(side);
}

void WelcomeFlowIllustration::draw_database(QPainter& painter, const QRectF& stage) const {
    const auto& t = tokens(theme_);
    const auto middle = stage.center().x();
    // A very slight breathing in the cylinder's girth -- alive without being
    // read as bouncing, which is why the amount is a fraction this small.
    const auto breathe = moving_
        ? 1.0 + breathe_amount * std::sin(turned_ * 2.0 * M_PI * breathe_cycles)
        : 1.0;
    const auto radius = stage.width() * 0.077 * breathe;
    const auto band = stage.height() * 0.054 * breathe;
    const auto top = stage.top() + stage.height() * 0.30;
    const auto bands = 3;
    const auto body_height = band * 2 * bands;

    // The cylinder: a body, three bands down it, and an ellipse closing each
    // end. Drawn from the bottom up so each band's front edge sits over the
    // one beneath it.
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor("#60A5FA"));
    painter.drawRect(QRectF(middle - radius, top, radius * 2, body_height));
    painter.setBrush(QColor("#3B82F6"));
    painter.drawEllipse(QPointF(middle, top + body_height), radius, band);
    for (int i = bands - 1; i >= 0; --i) {
        painter.setPen(QPen(t.primary_soft, 1.2));
        painter.setBrush(QColor(i % 2 ? "#93C5FD" : "#60A5FA"));
        painter.drawEllipse(QPointF(middle, top + band * 2 * i), radius, band);
    }
    painter.setPen(QPen(QColor("#3B82F6"), 1.6));
    painter.setBrush(t.primary_soft);
    painter.drawEllipse(QPointF(middle, top), radius, band);
}

void WelcomeFlowIllustration::draw_connectors(QPainter& painter, const QRectF& stage) const {
    const auto& t = tokens(theme_);
    // One line from the database out to each card, curving so the three do
    // not read as spokes. A gentle pulse in the ink, and the far end follows
    // wherever its card has drifted to, so the line never lets go of it.
    const auto pulse = moving_
        ? connector_pulse_amount * std::sin(turned_ * 2.0 * M_PI * connector_pulse_cycles)
        : 0.0;
    auto ink = t.primary;
    ink.setAlphaF(static_cast<float>(std::clamp(0.42 + pulse, 0.0, 1.0)));
    painter.setPen(QPen(ink, std::max(1.5, stage.width() / 190.0), Qt::SolidLine,
                        Qt::RoundCap));
    painter.setBrush(Qt::NoBrush);
    const auto from = stage.center();
    const auto scale = stage.width() / stage_width;
    for (std::size_t i = 0; i < items_.size() && i < resting_places().size(); ++i) {
        if (!items_[i].visible) continue;
        const auto at = resting_places()[i % resting_places().size()];
        const auto drift = drift_of(i, scale);
        const QPointF to(stage.left() + stage.width() * at.x() + drift.x(),
                         stage.top() + stage.height() * at.y() + drift.y());
        QPainterPath path;
        path.moveTo(from);
        path.cubicTo(QPointF((from.x() + to.x()) / 2, from.y()),
                     QPointF((from.x() + to.x()) / 2, to.y()), to);
        painter.drawPath(path);
    }
}

void WelcomeFlowIllustration::draw_card(QPainter& painter, const HeroOrbitItem& item,
                                        const QRectF& where) const {
    const auto& t = tokens(theme_);
    const bool warm = item.accent == t.gold;
    QPainterPath shape;
    shape.addRoundedRect(where, where.width() * 0.11, where.width() * 0.11);
    painter.setPen(Qt::NoPen);
    painter.fillPath(shape, warm ? t.gold_soft : t.primary_faint);
    painter.setPen(QPen(warm ? t.gold : QColor("#B8D8FB"), 1.6));
    painter.setBrush(Qt::NoBrush);
    painter.drawPath(shape);

    draw_icon(painter, item, QRectF(where.left(), where.top() + where.height() * 0.12,
                                    where.width(), where.height() * 0.46));

    auto lettering = font();
    lettering.setFamilies(t.family);
    lettering.setPointSizeF(std::max(6.5, where.height() * 0.115));
    lettering.setWeight(warm ? QFont::Bold : QFont::Medium);
    painter.setFont(lettering);
    painter.setPen(warm ? QColor("#8A5B00") : t.text_secondary);
    painter.drawText(QRectF(where.left(), where.top() + where.height() * 0.62,
                            where.width(), where.height() * 0.2),
                     Qt::AlignCenter, item.title);
    if (!item.subtitle.isEmpty()) {
        lettering.setPointSizeF(std::max(5.5, where.height() * 0.095));
        lettering.setWeight(QFont::Normal);
        painter.setFont(lettering);
        painter.setPen(t.text_muted);
        painter.drawText(QRectF(where.left(), where.top() + where.height() * 0.80,
                                where.width(), where.height() * 0.18),
                         Qt::AlignCenter, item.subtitle);
    }
}

void WelcomeFlowIllustration::draw_icon(QPainter& painter, const HeroOrbitItem& item,
                                        const QRectF& into) const {
    const auto& t = tokens(theme_);
    const auto middle = into.center().x();
    const auto unit = into.height() * 0.42;
    switch (item.icon) {
    case HeroIcon::Conceptual: {
        painter.setPen(QPen(QColor("#3B82F6"), 1.2));
        painter.setBrush(t.primary_soft);
        painter.drawRoundedRect(QRectF(middle - unit * 2.1, into.center().y() - unit * 0.5,
                                       unit * 1.2, unit), unit * 0.22, unit * 0.22);
        painter.drawRoundedRect(QRectF(middle + unit * 0.9, into.center().y() - unit * 0.5,
                                       unit * 1.2, unit), unit * 0.22, unit * 0.22);
        painter.setPen(QPen(t.gold, 1.2));
        painter.setBrush(t.gold_soft);
        QPolygonF diamond;
        diamond << QPointF(middle, into.center().y() - unit * 0.62)
                << QPointF(middle + unit * 0.62, into.center().y())
                << QPointF(middle, into.center().y() + unit * 0.62)
                << QPointF(middle - unit * 0.62, into.center().y());
        painter.drawPolygon(diamond);
        break;
    }
    case HeroIcon::Relational: {
        const QRectF grid(middle - unit * 1.5, into.center().y() - unit * 0.8, unit * 3, unit * 1.6);
        painter.setPen(QPen(QColor("#3B82F6"), 1.2));
        painter.setBrush(t.surface);
        painter.drawRect(grid);
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor("#93C5FD"));
        painter.drawRect(QRectF(grid.left(), grid.top(), grid.width(), grid.height() * 0.3));
        painter.setPen(QPen(QColor("#B8D8FB"), 1.0));
        painter.drawLine(QPointF(grid.center().x(), grid.top()),
                         QPointF(grid.center().x(), grid.bottom()));
        painter.drawLine(QPointF(grid.left(), grid.center().y() + grid.height() * 0.15),
                         QPointF(grid.right(), grid.center().y() + grid.height() * 0.15));
        break;
    }
    case HeroIcon::Sql: {
        painter.setPen(QPen(t.gold, 1.2));
        painter.setBrush(QColor("#FFF9E9"));
        QPainterPath page;
        const auto left = middle - unit * 1.1;
        const auto top = into.center().y() - unit * 0.95;
        page.moveTo(left, top);
        page.lineTo(left + unit * 1.4, top);
        page.lineTo(left + unit * 2.2, top + unit * 0.6);
        page.lineTo(left + unit * 2.2, top + unit * 1.9);
        page.lineTo(left, top + unit * 1.9);
        page.closeSubpath();
        painter.drawPath(page);
        break;
    }
    case HeroIcon::None:
        break;
    }
}

} // namespace erdflow::desktop
