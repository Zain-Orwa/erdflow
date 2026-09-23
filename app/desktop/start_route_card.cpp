// ERDFlow — settled work. Do not change, replace or re-style anything here to
// suit something new you have been asked to build. If what you are building
// genuinely contradicts what is here, stop and ask Zain, who owns this project:
// say what you want to change, what the application will LOOK like afterwards,
// and whether it is a gain or a loss. He decides. Fixing a real defect is not
// covered by this — fix it and say what was wrong. Full rule: CLAUDE.md.
#include "app/desktop/start_route_card.hpp"

#include <QEnterEvent>
#include <QFontMetricsF>
#include <QPainter>
#include <QPainterPath>

#include <algorithm>

namespace erdflow::desktop {
namespace {
constexpr int card_width = 180;
constexpr int card_height = 292;
constexpr double card_padding = 18;
// Where the icon sits, and how much room the words below it have.
constexpr double icon_top = 30;
constexpr double icon_height = 80;
} // namespace

const std::vector<StartRouteDefinition>& start_routes() {
    // The order is fixed by the specification and the copy is verbatim. Both
    // are product language: neither is to be reworded here.
    static const std::vector<StartRouteDefinition> routes{
        {StartRoute::Conceptual, "startRouteConceptual",
         "Conceptual Model First",
         "Start with entities, attributes and relationships (ERD).",
         "Best for brainstorming and early design.", true, nullptr},
        {StartRoute::RelationalDesign, "startRouteRelational",
         "Relational Design First",
         "Start directly with tables, columns, keys and constraints.",
         "Best when you already know your data structure.", false, "Coming soon"},
        {StartRoute::Sql, "startRouteSql",
         "SQL First",
         "Write, paste or import SQL to build the relational design.",
         "Best for existing databases or SQL scripts.", false, "Coming soon"},
        {StartRoute::Template, "startRouteTemplate",
         "From Template / Example",
         "Use a ready-to-go template and adapt it.",
         "Great for learning and common use cases.", true, nullptr},
        {StartRoute::Import, "startRouteImport",
         "Import Existing",
         "Import an existing project, model, SQL file or database source.",
         "Continue working from what you already have.", true, nullptr},
    };
    return routes;
}

StartRouteCard::StartRouteCard(const StartRouteDefinition& what, QWidget* parent)
    : QAbstractButton(parent), what_(what) {
    setObjectName(QString::fromLatin1(what.object_name));
    setCheckable(true);
    setEnabled(what.enabled);
    setCursor(what.enabled ? Qt::PointingHandCursor : Qt::ArrowCursor);
    setFocusPolicy(Qt::StrongFocus);
    // What the platform reads out. A card is a control and has to say so.
    setText(QString::fromLatin1(what.title));
    setAccessibleName(QString::fromLatin1(what.title));
    setAccessibleDescription(QString::fromLatin1(what.body));
    if (!what.enabled)
        setToolTip(QStringLiteral(
            "Starting directly from a relational design is not enabled yet. "
            "It needs relations that can be made by hand, which is still being built."));
}

QSize StartRouteCard::sizeHint() const { return {card_width, card_height}; }

void StartRouteCard::wear(ThemeId id) {
    theme_ = id;
    update();
}

void StartRouteCard::enterEvent(QEnterEvent* event) {
    QAbstractButton::enterEvent(event);
    under_pointer_ = true;
    update();
}

void StartRouteCard::leaveEvent(QEvent* event) {
    QAbstractButton::leaveEvent(event);
    under_pointer_ = false;
    update();
}

void StartRouteCard::paintEvent(QPaintEvent*) {
    const auto& t = tokens(theme_);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const QRectF box(0.5, 0.5, width() - 1.0, height() - 1.0);
    const bool lit = isChecked();
    const bool hovered = under_pointer_ && isEnabled();

    // A chosen card is bordered in the primary and filled a shade towards it.
    // Never a dark filled card: the interface stays mostly white, and a card
    // that inverts would shout over the four beside it.
    auto fill = lit ? t.selected_card_surface : t.surface;
    if (!isEnabled()) fill = t.window_background;
    QPainterPath shape;
    shape.addRoundedRect(box, t.radius_large_card, t.radius_large_card);

    if (hovered && !lit) {
        // The gentle lift the specification asks for, drawn rather than
        // translated: nothing moves, so a row of cards does not twitch as the
        // pointer crosses it.
        const auto& shade = t.shadow_card_hover;
        for (int step = 6; step >= 1; --step) {
            auto wash = shade.ink;
            wash.setAlphaF(static_cast<float>(wash.alphaF() / (step * 2.4)));
            QPainterPath under;
            under.addRoundedRect(box.adjusted(-step, -step + shade.dy / 3.0, step, step),
                                 t.radius_large_card + step, t.radius_large_card + step);
            painter.fillPath(under, wash);
        }
    }
    painter.fillPath(shape, fill);
    const auto edge = !isEnabled() ? t.border_soft
                    : lit ? t.primary
                    : hovered ? QColor("#B8D8FB") : t.border_soft;
    painter.setPen(QPen(edge, lit ? 2.0 : 1.0));
    painter.setBrush(Qt::NoBrush);
    painter.drawPath(shape);

    // The ring that says where the keyboard is. Drawn inside the border so a
    // focused card is never confused with a chosen one.
    if (hasFocus()) {
        auto ring = t.primary;
        ring.setAlphaF(0.45f);
        painter.setPen(QPen(ring, 2.0));
        painter.drawRoundedRect(box.adjusted(3, 3, -3, -3),
                                t.radius_large_card - 3, t.radius_large_card - 3);
    }

    paint_icon(painter, QRectF(0, icon_top, width(), icon_height));

    // A route that cannot be taken yet says so on its face rather than only in
    // a tooltip, which nobody finds unless they already suspect something.
    if (what_.badge) {
        auto small = font();
        small.setFamilies(t.family);
        small.setPointSizeF(9.0);
        small.setWeight(QFont::DemiBold);
        painter.setFont(small);
        const QFontMetricsF measured(small);
        const auto words = QString::fromLatin1(what_.badge);
        const QRectF pill(card_padding - 4, 8, measured.horizontalAdvance(words) + 16, 19);
        painter.setPen(Qt::NoPen);
        painter.setBrush(t.gold_soft);
        painter.drawRoundedRect(pill, 9.5, 9.5);
        painter.setPen(QColor("#8A5B00"));
        painter.drawText(pill, Qt::AlignCenter, words);
        painter.setBrush(Qt::NoBrush);
    }

    const auto ink = isEnabled() ? t.text_primary : t.text_disabled;
    const auto body_ink = isEnabled() ? t.text_secondary : t.text_disabled;
    const auto helper_ink = isEnabled() ? t.text_muted : t.text_disabled;
    const auto room = width() - card_padding * 2;

    auto title = font();
    title.setFamilies(t.family);
    title.setPointSizeF(t.card_title.size * 0.75);
    title.setWeight(QFont::Bold);
    painter.setFont(title);
    painter.setPen(ink);
    const QRectF title_box(card_padding, 118, room, 46);
    painter.drawText(title_box, Qt::TextWordWrap | Qt::AlignLeft | Qt::AlignTop,
                     QString::fromLatin1(what_.title));

    auto body = font();
    body.setFamilies(t.family);
    body.setPointSizeF(13.5 * 0.75);
    painter.setFont(body);
    painter.setPen(body_ink);
    // The body takes the room it needs and the helper follows it, rather than
    // both sitting at fixed heights. The five differ by two lines between
    // them, and at fixed heights the longest of each ran off the card.
    const QRectF body_room(card_padding, 168, room, 96);
    const auto body_took = QFontMetricsF(body).boundingRect(
        body_room, Qt::TextWordWrap | Qt::AlignLeft | Qt::AlignTop,
        QString::fromLatin1(what_.body));
    painter.drawText(body_room, Qt::TextWordWrap | Qt::AlignLeft | Qt::AlignTop,
                     QString::fromLatin1(what_.body));

    auto helper = font();
    helper.setFamilies(t.family);
    helper.setPointSizeF(12.5 * 0.75);
    painter.setFont(helper);
    painter.setPen(helper_ink);
    const auto helper_top = std::min<double>(body_room.top() + body_took.height() + 14,
                                             height() - card_padding - 34);
    painter.drawText(QRectF(card_padding, helper_top, room,
                            height() - helper_top - 10),
                     Qt::TextWordWrap | Qt::AlignLeft | Qt::AlignTop,
                     QString::fromLatin1(what_.helper));
}

// The five marks, drawn rather than fetched. Each is the smallest picture that
// says what its route starts from: two entities and a relationship, a table, a
// page of SQL, a template with its wand, a file arriving.
void StartRouteCard::paint_icon(QPainter& painter, const QRectF& into) const {
    const auto& t = tokens(theme_);
    const auto dim = !isEnabled();
    const auto blue = dim ? t.text_disabled : QColor("#3B82F6");
    const auto pale = dim ? t.window_background : t.primary_soft;
    const auto faint = dim ? t.window_background : t.primary_faint;
    const auto gold = dim ? t.text_disabled : t.gold;
    const auto middle = into.center().x();
    painter.setRenderHint(QPainter::Antialiasing, true);

    switch (what_.route) {
    case StartRoute::Conceptual: {
        // Two entities with a relationship between them. The gold is small on
        // purpose: it is the one warm note in a blue interface.
        painter.setPen(QPen(blue, 1.4));
        painter.setBrush(pale);
        painter.drawRoundedRect(QRectF(middle - 64, into.top() + 8, 39, 31), 5, 5);
        painter.drawRoundedRect(QRectF(middle + 25, into.top() + 8, 39, 31), 5, 5);
        painter.setPen(QPen(t.text_muted, 1.0));
        painter.drawLine(QPointF(middle - 25, into.top() + 24), QPointF(middle - 17, into.top() + 24));
        painter.drawLine(QPointF(middle + 17, into.top() + 24), QPointF(middle + 25, into.top() + 24));
        painter.setPen(QPen(gold, 2.0));
        painter.setBrush(dim ? t.window_background : t.gold_soft);
        QPolygonF diamond;
        diamond << QPointF(middle, into.top() + 9) << QPointF(middle + 16, into.top() + 24)
                << QPointF(middle, into.top() + 39) << QPointF(middle - 16, into.top() + 24);
        painter.drawPolygon(diamond);
        break;
    }
    case StartRoute::RelationalDesign: {
        // A table: a header row and its cells.
        const QRectF grid(middle - 44, into.top() + 6, 88, 66);
        painter.setPen(QPen(blue, 1.4));
        painter.setBrush(faint);
        painter.drawRoundedRect(grid, 6, 6);
        QPainterPath header;
        header.addRoundedRect(QRectF(grid.left(), grid.top(), grid.width(), 20), 6, 6);
        painter.fillPath(header.intersected([&] {
            QPainterPath whole;
            whole.addRect(QRectF(grid.left(), grid.top(), grid.width(), 20));
            return whole;
        }()), dim ? t.border_soft : QColor("#93C5FD"));
        painter.setPen(QPen(dim ? t.border_soft : QColor("#B8D8FB"), 1.0));
        painter.drawLine(QPointF(grid.left() + 29, grid.top()), QPointF(grid.left() + 29, grid.bottom()));
        painter.drawLine(QPointF(grid.left() + 58, grid.top()), QPointF(grid.left() + 58, grid.bottom()));
        painter.drawLine(QPointF(grid.left(), grid.top() + 41), QPointF(grid.right(), grid.top() + 41));
        break;
    }
    case StartRoute::Sql: {
        // A page of SQL, in the warm accent rather than the blue, so the three
        // modelling routes and the writing route are told apart at a glance.
        painter.setPen(QPen(gold, 1.4));
        painter.setBrush(dim ? t.window_background : t.gold_soft);
        painter.drawRoundedRect(QRectF(middle - 29, into.top() + 4, 58, 72), 7, 7);
        auto lettering = font();
        lettering.setFamilies(t.family);
        lettering.setPointSizeF(14);
        lettering.setWeight(QFont::Bold);
        painter.setFont(lettering);
        painter.setPen(dim ? t.text_disabled : QColor("#8A5B00"));
        painter.drawText(QRectF(middle - 29, into.top() + 4, 58, 72), Qt::AlignCenter, "SQL");
        break;
    }
    case StartRoute::Template: {
        // A template, with the small lavender spark that says it is a
        // starting point rather than a blank page.
        painter.setPen(QPen(dim ? t.text_disabled : t.lavender, 1.4));
        painter.setBrush(dim ? t.window_background : QColor("#F8F7FF"));
        painter.drawRoundedRect(QRectF(middle - 30, into.top() + 5, 54, 70), 7, 7);
        painter.setPen(QPen(dim ? t.text_disabled : t.lavender, 1.8));
        const QPointF spark(middle + 24, into.top() + 14);
        painter.drawLine(spark + QPointF(-7, 0), spark + QPointF(7, 0));
        painter.drawLine(spark + QPointF(0, -7), spark + QPointF(0, 7));
        painter.drawLine(spark + QPointF(-4, -4), spark + QPointF(4, 4));
        painter.drawLine(spark + QPointF(-4, 4), spark + QPointF(4, -4));
        break;
    }
    case StartRoute::Import: {
        // A file with something arriving in it. An outline rather than a solid
        // mark, so it belongs to the same family as the other four.
        painter.setPen(QPen(blue, 1.4));
        painter.setBrush(faint);
        QPainterPath page;
        page.moveTo(middle - 31, into.top() + 6);
        page.lineTo(middle + 16, into.top() + 6);
        page.lineTo(middle + 31, into.top() + 21);
        page.lineTo(middle + 31, into.top() + 73);
        page.lineTo(middle - 31, into.top() + 73);
        page.closeSubpath();
        painter.drawPath(page);
        painter.setPen(QPen(dim ? t.text_disabled : t.primary, 3.4, Qt::SolidLine,
                            Qt::RoundCap, Qt::RoundJoin));
        painter.drawLine(QPointF(middle, into.top() + 60), QPointF(middle, into.top() + 26));
        painter.drawLine(QPointF(middle - 13, into.top() + 39), QPointF(middle, into.top() + 26));
        painter.drawLine(QPointF(middle + 13, into.top() + 39), QPointF(middle, into.top() + 26));
        break;
    }
    }
}

} // namespace erdflow::desktop
