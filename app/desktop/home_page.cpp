// ERDFlow — settled work. Do not change, replace or re-style anything here to
// suit something new you have been asked to build. If what you are building
// genuinely contradicts what is here, stop and ask Zain, who owns this project:
// say what you want to change, what the application will LOOK like afterwards,
// and whether it is a gain or a loss. He decides. Fixing a real defect is not
// covered by this — fix it and say what was wrong. Full rule: CLAUDE.md.
#include "app/desktop/home_page.hpp"

#include <QFontMetricsF>
#include <QLabel>
#include <QListWidget>
#include <QPainter>
#include <QPainterPath>
#include <QResizeEvent>
#include <QScrollArea>
#include <QLineEdit>
#include <QHBoxLayout>
#include <QVBoxLayout>

#include <algorithm>

namespace erdflow::desktop {
namespace {
// The reference geometry the canonical drawing is authored at. These are the
// proportions the design was decided in; the page is laid out responsively
// around them rather than scaled to them.
constexpr int sidebar_width = 206;
constexpr int learning_width = 306;
constexpr int centre_side_padding = 36;
constexpr int centre_top_padding = 52;
constexpr int nav_row_height = 44;
constexpr int nav_outer_margin = 14;

// Where the page stops trying to hold three columns. The learning panel is the
// first to go, being the one nothing depends on; the sidebar follows. Both are
// deliberate points rather than a gradual squeeze, because a column that
// shrinks until its words break is worse than one that is not there.
constexpr int learning_survives_above = 1180;
constexpr int sidebar_survives_above = 880;

// The nine places the sidebar can send somebody, in the order the
// specification fixes. The blank entries are the two rules between groups.
struct NavRow { const char* label; bool separator; };
const std::vector<NavRow>& nav_rows() {
    static const std::vector<NavRow> rows{
        {"Home", false}, {"New Project", false}, {"Open Project", false}, {"Recent", false},
        {"", true},
        {"Examples", false}, {"Templates", false},
        {"", true},
        {"Import", false},
        {"", true},
        {"Settings", false}, {"Help", false},
    };
    return rows;
}

// A label given the size and weight a token names, in the theme's own face.
QLabel* written(const QString& text, const TextStyle& style, const QColor& ink,
                const QStringList& family, QWidget* parent) {
    auto* label = new QLabel(text, parent);
    auto font = label->font();
    font.setFamilies(family);
    font.setPointSizeF(style.size * 0.75);   // the tokens are in pixels
    font.setWeight(static_cast<QFont::Weight>(style.weight));
    label->setFont(font);
    label->setStyleSheet(QStringLiteral("color: %1; background: transparent;").arg(ink.name()));
    label->setWordWrap(true);
    return label;
}
} // namespace

HomePage::HomePage(QWidget* parent) : QWidget(parent) {
    setObjectName("homePage");
    setAutoFillBackground(false);
    build_sidebar();
    build_centre();
    build_learning();
    wear(theme_);
}

void HomePage::build_sidebar() {
    sidebar_ = new QListWidget(this);
    sidebar_->setObjectName("homeSidebar");
    sidebar_->setFrameShape(QFrame::NoFrame);
    sidebar_->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    // A real list rather than a painted one, so that arrow keys, focus, tab
    // order and the platform's own accessibility all work without any of it
    // having to be written again here.
    for (const auto& row : nav_rows()) {
        auto* item = new QListWidgetItem(QString::fromLatin1(row.label), sidebar_);
        if (row.separator) {
            item->setFlags(Qt::NoItemFlags);
            item->setSizeHint(QSize(sidebar_width, 17));
        } else {
            item->setSizeHint(QSize(sidebar_width, nav_row_height));
        }
    }
    sidebar_->setCurrentRow(0);
    connect(sidebar_, &QListWidget::itemActivated, this, [this](QListWidgetItem* item) {
        if (!item) return;
        const auto label = item->text();
        if (label == "Open Project" && open_project) open_project();
        else if (label == "New Project" && new_project) new_project();
        else if (label == "Examples" && open_example) open_example();
    });
}

void HomePage::build_centre() {
    // The centre scrolls rather than compresses. A window too short for the
    // form must let somebody reach the rest of it, not shrink the rest of it
    // until it cannot be read.
    centre_scroll_ = new QScrollArea(this);
    centre_scroll_->setObjectName("homeCentreScroll");
    centre_scroll_->setFrameShape(QFrame::NoFrame);
    centre_scroll_->setWidgetResizable(true);
    centre_scroll_->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    centre_ = new QWidget(centre_scroll_);
    centre_->setObjectName("homeCentre");
    centre_scroll_->setWidget(centre_);
}

void HomePage::build_learning() {
    learning_ = new QWidget(this);
    learning_->setObjectName("homeLearningPanel");
}

void HomePage::wear(ThemeId id) {
    theme_ = id;
    const auto& t = tokens(id);

    // The sidebar's rows, in the states the specification names: a chosen row
    // filled with the primary and written in white, a hovered one on the pale
    // surface. Given as a sheet rather than a delegate because these are
    // exactly the three states a list already has.
    sidebar_->setStyleSheet(QStringLiteral(R"(
        QListWidget#homeSidebar {
            background: %1;
            border: none;
            padding: %6px %7px %6px %7px;
            font-size: %8pt;
        }
        QListWidget#homeSidebar::item {
            border-radius: %5px;
            padding-left: 14px;
            color: %2;
        }
        QListWidget#homeSidebar::item:hover {
            background: %3;
            color: %4;
        }
        QListWidget#homeSidebar::item:selected {
            background: %9;
            color: %10;
        }
    )").arg(t.sidebar_surface.name(), t.text_primary.name(), t.hover_surface.name(),
            t.text_primary.name())
       .arg(t.radius_nav_item).arg(17).arg(nav_outer_margin)
       .arg(t.nav.size * 0.75)
       .arg(t.primary.name(), QStringLiteral("#FFFFFF")));

    // The centre and the learning panel are rebuilt rather than restyled: both
    // are made of laid-out text whose colours are decided as it is built, and
    // rebuilding is simpler to follow than reaching back into every label.
    qDeleteAll(centre_->findChildren<QWidget*>(QString(), Qt::FindDirectChildrenOnly));
    delete centre_->layout();
    auto* column = new QVBoxLayout(centre_);
    column->setContentsMargins(centre_side_padding, centre_top_padding, centre_side_padding, 36);
    column->setSpacing(0);
    // The welcome and the illustration share the top of the centre, the words
    // on the left and the drawing on the right, as the canonical layout has
    // them. Where there is no room for both the drawing gives way: it is
    // decoration, and the words are not.
    auto* top = new QHBoxLayout;
    top->setSpacing(24);
    auto* greeting = new QVBoxLayout;
    greeting->setSpacing(0);
    greeting->addWidget(written("Welcome to ERDFlow", t.hero_title, t.text_heading,
                                t.family, centre_));
    greeting->addSpacing(8);
    greeting->addWidget(written("Design. Model. Convert. Generate.", t.hero_subtitle,
                                QColor("#526981"), t.family, centre_));
    greeting->addStretch(1);
    top->addLayout(greeting, 1);
    hero_ = new WelcomeFlowIllustration(centre_);
    hero_->wear(theme_);
    top->addWidget(hero_, 0, Qt::AlignTop);
    column->addLayout(top);
    column->addSpacing(28);
    column->addWidget(written("Create a new project", t.section_title, t.text_primary,
                              t.family, centre_));
    column->addSpacing(22);

    // The five routes. Rebuilt with the rest of the centre so each card is
    // dressed in the theme that is being worn, and remembered in order so the
    // choice can be moved between them by keyboard as well as by pointer.
    card_row_ = new QWidget(centre_);
    card_row_->setObjectName("startRouteGrid");
    cards_.clear();
    for (const auto& what : start_routes()) {
        auto* card = new StartRouteCard(what, card_row_);
        card->wear(theme_);
        card->setChecked(what.route == chosen_);
        connect(card, &QAbstractButton::clicked, this, [this, route = what.route] {
            chosen_ = route;
            for (auto* one : cards_) one->setChecked(one->route() == route);
            if (route_selected) route_selected(route);
        });
        cards_.push_back(card);
    }
    column->addWidget(card_row_);
    column->addSpacing(30);

    // What the project is called and where it goes, asked beside the route
    // rather than in a dialog after it.
    details_ = new ProjectDetailsForm(centre_);
    details_->wear(theme_);
    details_->ask_where = [this](const QString& start) {
        return ask_where ? ask_where(start) : QString();
    };
    details_->create = [this] { if (route_chosen) route_chosen(chosen_); };
    details_->cancel = [this] { if (leave) leave(); };
    column->addWidget(details_);
    column->addStretch(1);

    qDeleteAll(learning_->findChildren<QWidget*>(QString(), Qt::FindDirectChildrenOnly));
    delete learning_->layout();
    auto* panel = new QVBoxLayout(learning_);
    panel->setContentsMargins(35, 80, 33, 30);
    panel->setSpacing(0);
    panel->addWidget(written("From ideas\nto real databases.", TextStyle{16, 400},
                             QColor("#526981"), t.family, learning_));
    panel->addSpacing(34);
    auto* rule = new QWidget(learning_);
    rule->setObjectName("homeAccentRule");
    rule->setFixedSize(51, 3);
    rule->setStyleSheet(QStringLiteral("background: %1; border-radius: 1px;").arg(t.primary.name()));
    panel->addWidget(rule);
    panel->addSpacing(40);
    panel->addWidget(written("Learn more", TextStyle{18, 700}, t.text_primary, t.family, learning_));
    panel->addSpacing(22);
    struct Lesson { const char* title; const char* body; };
    for (const auto& lesson : std::vector<Lesson>{
             {"Conceptual Modeling", "Design the big picture with entities and relationships."},
             {"Relational Modeling", "Define tables, columns, keys and constraints."},
             {"SQL Generation", "Create and export SQL scripts for your database."},
             {"End-to-End Flow", "From ERD to SQL and real data."}}) {
        panel->addWidget(written(QString::fromLatin1(lesson.title), TextStyle{15, 700},
                                 t.text_primary, t.family, learning_));
        panel->addSpacing(4);
        panel->addWidget(written(QString::fromLatin1(lesson.body), TextStyle{13, 400},
                                 t.text_muted, t.family, learning_));
        panel->addSpacing(22);
    }
    panel->addStretch(1);
    for (const auto* link : {"Open an example project", "View tutorials"}) {
        panel->addWidget(written(QString::fromLatin1(link), TextStyle{14, 400},
                                 t.primary, t.family, learning_));
        panel->addSpacing(14);
    }
    panel->addSpacing(20);

    lay_out();
    update();
}

// The cards sit in a row and wrap when the row runs out. They keep their own
// width rather than being squeezed: a card narrow enough to break its own
// words has stopped being readable, which the specification asks us not to do.
// How many cards fit is worked out from the room the centre was just given,
// rather than from any widget's current width. Qt applies a geometry when it
// is ready to; asking a widget how wide it is in the middle of laying it out
// gets the answer from before, which put every card on a line of its own.
void HomePage::lay_out_cards() {
    if (!card_row_ || cards_.empty()) return;
    constexpr int gap = 12;
    const auto each = cards_.front()->sizeHint();
    const auto room = std::max(each.width(), centre_room_);
    const auto across = std::max(1, (room + gap) / (each.width() + gap));
    auto x = 0;
    auto y = 0;
    int on_this_row = 0;
    for (auto* card : cards_) {
        if (on_this_row == across) {
            on_this_row = 0;
            x = 0;
            y += each.height() + gap;
        }
        card->setGeometry(x, y, each.width(), each.height());
        x += each.width() + gap;
        ++on_this_row;
    }
    const auto rows = (static_cast<int>(cards_.size()) + across - 1) / across;
    card_row_->setFixedHeight(rows * each.height() + (rows - 1) * gap);
}

void HomePage::lay_out() {
    const auto tall = height();
    const bool with_learning = width() >= learning_survives_above;
    const bool with_sidebar = width() >= sidebar_survives_above;

    auto left = 0;
    sidebar_->setVisible(with_sidebar);
    if (with_sidebar) {
        sidebar_->setGeometry(0, 0, sidebar_width, tall);
        left = sidebar_width;
    }
    const auto right = with_learning ? learning_width : 0;
    learning_->setVisible(with_learning);
    if (with_learning) learning_->setGeometry(width() - learning_width, 0, learning_width, tall);
    const auto centre_width = std::max(0, width() - left - right);
    centre_scroll_->setGeometry(left, 0, centre_width, tall);
    // Less the padding either side, and less the room a scrollbar takes when
    // the centre is taller than the window.
    centre_room_ = centre_width - centre_side_padding * 2 - 18;
    lay_out_cards();
}

void HomePage::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    lay_out();
}

void HomePage::paintEvent(QPaintEvent*) {
    const auto& t = tokens(theme_);
    QPainter painter(this);
    // The three surfaces, and the rules between them. Painted rather than set
    // as widget backgrounds so the boundaries are exactly where the geometry
    // says they are and not a pixel either side.
    painter.fillRect(rect(), t.window_background);
    const auto centre = centre_scroll_->geometry();
    painter.fillRect(centre, t.surface);
    if (learning_->isVisible()) {
        painter.fillRect(learning_->geometry(), t.learning_surface);
        // A soft abstract wave at the foot of the panel, in the theme's own
        // pale blues. Decoration, and the only thing here that is.
        const auto box = learning_->geometry();
        painter.setRenderHint(QPainter::Antialiasing, true);
        QPainterPath first;
        first.moveTo(box.left(), box.top() + box.height() * 0.87);
        first.cubicTo(box.left() + box.width() * 0.3, box.top() + box.height() * 0.81,
                      box.left() + box.width() * 0.6, box.top() + box.height() * 0.95,
                      box.right(), box.top() + box.height() * 0.83);
        first.lineTo(box.right(), box.bottom());
        first.lineTo(box.left(), box.bottom());
        painter.fillPath(first, t.primary_soft);
        QPainterPath second;
        second.moveTo(box.left(), box.top() + box.height() * 0.93);
        second.cubicTo(box.left() + box.width() * 0.4, box.top() + box.height() * 0.86,
                       box.left() + box.width() * 0.64, box.top() + box.height() * 0.99,
                       box.right(), box.top() + box.height() * 0.90);
        second.lineTo(box.right(), box.bottom());
        second.lineTo(box.left(), box.bottom());
        auto deeper = t.primary_soft;
        deeper = QColor(deeper.red() - 14, deeper.green() - 6, deeper.blue());
        painter.fillPath(second, deeper);
        painter.setPen(QPen(t.border_soft, 1.0));
        painter.drawLine(box.left(), box.top(), box.left(), box.bottom());
    }
    if (sidebar_->isVisible()) {
        painter.setPen(QPen(t.border_soft, 1.0));
        painter.drawLine(sidebar_width - 1, 0, sidebar_width - 1, height());
        // The rules between the sidebar's groups.
        const auto& rows = nav_rows();
        auto y = nav_outer_margin;
        for (std::size_t i = 0; i < rows.size(); ++i) {
            const auto tall_row = rows[i].separator ? 17 : nav_row_height;
            if (rows[i].separator)
                painter.drawLine(28, y + 8, sidebar_width - 28, y + 8);
            y += tall_row;
        }
    }
}

int HomePage::chosen_row() const { return sidebar_->currentRow(); }

QStringList HomePage::sidebar_labels() const {
    QStringList labels;
    for (int i = 0; i < sidebar_->count(); ++i) {
        const auto text = sidebar_->item(i)->text();
        if (!text.isEmpty()) labels << text;
    }
    return labels;
}

} // namespace erdflow::desktop
