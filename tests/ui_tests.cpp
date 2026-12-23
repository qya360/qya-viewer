#include <windows.h>
#include <gdiplus.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "qya/ui/ui.h"

using namespace ui;

namespace {

int gFailures = 0;

void check(bool ok, const char* expression, int line)
{
    if (!ok) {
        ++gFailures;
        std::printf("FAIL line %d: %s\n", line, expression);
    }
}

#define CHECK(expr) check((expr), #expr, __LINE__)

void testGeometry()
{
    const Rect rect{ 10.0f, 20.0f, 100.0f, 50.0f };
    CHECK(rect.right() == 110.0f);
    CHECK(rect.bottom() == 70.0f);
    CHECK(rect.contains(Point{ 10.0f, 20.0f }));
    CHECK(!rect.contains(Point{ 110.0f, 20.0f }));
    const Rect other{ 60.0f, 40.0f, 100.0f, 100.0f };
    const Rect hit = rect.intersected(other);
    CHECK(hit.x == 60.0f && hit.y == 40.0f && hit.width == 50.0f && hit.height == 30.0f);
    const Rect miss = rect.intersected(Rect{ 200.0f, 200.0f, 10.0f, 10.0f });
    CHECK(miss.empty());
    const Rect inset = rect.inset(Padding(5.0f, 10.0f, 5.0f, 10.0f));
    CHECK(inset.x == 15.0f && inset.y == 30.0f && inset.width == 90.0f && inset.height == 30.0f);
}

void testTokens()
{
    const theme::Tokens& t = theme::tokens();
    CHECK(t.glassTop.a == 83);
    CHECK(t.glassTop.r == 26 && t.glassTop.g == 40 && t.glassTop.b == 66);
    CHECK(t.glassBot.a == 74);
    CHECK(t.glassBot.r == 36 && t.glassBot.g == 52 && t.glassBot.b == 82);
    CHECK(t.textPrimary == Color::rgb(242, 245, 249));
    CHECK(t.accent == Color::rgb(96, 150, 220));
    CHECK(t.glassRadius == 8.0f);
    CHECK(t.windowMargin == 0.0f);
    CHECK(theme::glassTopColor(38.0f).a == 83);
    CHECK(theme::pageGlassTopColor(38.0f).a == 255);
    CHECK(theme::pageGlassBottomColor(38.0f).a == 246);
}

void testBoxLayout()
{
    Page page;
    page.setBounds(Rect{ 0.0f, 0.0f, 200.0f, 100.0f });

    Widget* row = page.add<Widget>();
    row->setLayout(std::make_unique<HBoxLayout>(10.0f, Padding(5.0f)));
    Widget* first = row->add<Widget>();
    Widget* middle = row->add<Widget>();
    Widget* last = row->add<Widget>();
    first->setSize(30.0f, 20.0f);
    middle->setSize(30.0f, 20.0f);
    middle->setStretch(1.0f);
    last->setSize(30.0f, 20.0f);

    page.setLayout(std::make_unique<VBoxLayout>(0.0f, Padding(0.0f)));
    page.applyLayout();

    CHECK(row->bounds().x == 0.0f && row->bounds().y == 0.0f);
    CHECK(row->bounds().width == 200.0f);
    CHECK(std::fabs(row->bounds().height - 30.0f) < 0.01f);
    CHECK(first->bounds().x == 5.0f && std::fabs(first->bounds().width - 30.0f) < 0.01f);
    CHECK(std::fabs(middle->bounds().x - 45.0f) < 0.01f && std::fabs(middle->bounds().width - 110.0f) < 0.01f);
    CHECK(std::fabs(last->bounds().x - 165.0f) < 0.01f && std::fabs(last->bounds().width - 30.0f) < 0.01f);
    CHECK(first->bounds().height == 20.0f && middle->bounds().y == 5.0f);
}

void testGridLayout()
{
    auto layout = std::make_unique<GridLayout>(2, 10.0f, 4.0f, Padding(5.0f));
    GridLayout* grid = layout.get();
    Page page;
    page.setBounds(Rect{ 0.0f, 0.0f, 200.0f, 100.0f });
    Widget* cell0 = page.add<Widget>();
    Widget* cell1 = page.add<Widget>();
    Widget* cell2 = page.add<Widget>();
    cell0->setSize(0.0f, 20.0f);
    cell1->setSize(0.0f, 20.0f);
    cell2->setSize(0.0f, 20.0f);
    grid->place(cell0, 0, 0);
    grid->place(cell1, 0, 1);
    grid->place(cell2, 1, 0);
    page.setLayout(std::move(layout));

    CHECK(cell0->bounds().x == 5.0f && cell0->bounds().y == 5.0f);
    CHECK(std::fabs(cell0->bounds().width - 90.0f) < 0.01f);
    CHECK(std::fabs(cell1->bounds().x - 105.0f) < 0.01f);
    CHECK(std::fabs(cell2->bounds().y - 29.0f) < 0.01f);
}

void testHitTestTransparency()
{
    Page page;
    page.setBounds(Rect{ 0.0f, 0.0f, 200.0f, 100.0f });

    Widget* lower = page.add<Widget>();
    lower->setBounds(Rect{ 0.0f, 0.0f, 200.0f, 100.0f });

    Widget* overlay = page.add<Widget>();
    overlay->setBounds(Rect{ 0.0f, 0.0f, 200.0f, 100.0f });
    overlay->setHitTransparent(true);
    Widget* deep = overlay->add<Widget>();
    deep->setBounds(Rect{ 50.0f, 50.0f, 20.0f, 20.0f });

    CHECK(page.hitTest(Point{ 60.0f, 60.0f }) == deep);
    CHECK(page.hitTest(Point{ 10.0f, 10.0f }) == lower);
    CHECK(page.hitTest(Point{ 220.0f, 10.0f }) == nullptr);
}

void testClickFocusAndKeyboard()
{
    Page page;
    page.setBounds(Rect{ 0.0f, 0.0f, 300.0f, 100.0f });
    auto first = std::make_unique<Button>(L"One");
    auto second = std::make_unique<Button>(L"Two");
    Button* firstButton = first.get();
    Button* secondButton = second.get();
    firstButton->setBounds(Rect{ 10.0f, 10.0f, 80.0f, 30.0f });
    secondButton->setBounds(Rect{ 100.0f, 10.0f, 80.0f, 30.0f });
    int firstClicks = 0;
    int secondClicks = 0;
    firstButton->setOnClicked([&firstClicks] { ++firstClicks; });
    secondButton->setOnClicked([&secondClicks] { ++secondClicks; });
    page.add(std::move(first));
    page.add(std::move(second));

    page.pointerDown(Point{ 20.0f, 20.0f });
    page.pointerUp(Point{ 20.0f, 20.0f });
    CHECK(firstClicks == 1);
    CHECK(page.focusedWidget() == firstButton);

    page.keyDown(Key::Tab, false, false, false);
    CHECK(page.focusedWidget() == secondButton);
    page.keyDown(Key::Enter, false, false, false);
    CHECK(secondClicks == 1);

    page.keyDown(Key::Tab, false, true, false);
    CHECK(page.focusedWidget() == firstButton);

    // Press on empty background clears focus.
    page.pointerDown(Point{ 5.0f, 90.0f });
    page.pointerUp(Point{ 5.0f, 90.0f });
    CHECK(page.focusedWidget() == nullptr);

    // Disabled button ignores clicks.
    firstButton->setEnabled(false);
    page.pointerDown(Point{ 20.0f, 20.0f });
    page.pointerUp(Point{ 20.0f, 20.0f });
    CHECK(firstClicks == 1);
}

void testLabelsAndPreferredSizes()
{
    Label shortLabel(L"A");
    Label longLabel(L"AAAAAAAAAAAAAAAAAAAAAAAAAAAA");
    CHECK(shortLabel.preferredSize().width > 0.0f);
    CHECK(longLabel.preferredSize().width > shortLabel.preferredSize().width);

    Icon icon(L"M4 4 L20 20");
    CHECK(icon.preferredSize().width == theme::tokens().iconSize);
    CHECK(icon.preferredSize().height == theme::tokens().iconSize);

    Button button(L"搜索");
    button.setIcon(L"M4 4 L20 20");
    const Size withIcon = button.preferredSize();
    Button plain(L"搜索");
    CHECK(withIcon.width > plain.preferredSize().width);
    CHECK(withIcon.height == theme::tokens().controlHeight);

    IconButton iconButton(L"M4 4 L20 20");
    CHECK(iconButton.preferredSize().width == theme::tokens().controlHeight);
    CHECK(iconButton.preferredSize().height == theme::tokens().controlHeight);
}

void testRenderPixels()
{
    Page page;
    page.setBounds(Rect{ 0.0f, 0.0f, 240.0f, 160.0f });
    page.setLayout(std::make_unique<VBoxLayout>(8.0f, Padding(10.0f)));
    Label* title = page.add<Label>(L"标题", Label::TextType::Title);
    (void)title;
    Button* primary = page.add<Button>(L"确定", Button::Kind::Primary);
    page.applyLayout();

    const Rect abs = primary->absoluteBounds();
    CHECK(abs.width > 20.0f && abs.height > 10.0f);

    Gdiplus::Bitmap surface(240, 160, PixelFormat32bppARGB);
    {
        Gdiplus::Graphics g(&surface);
        g.Clear(Gdiplus::Color(0, 0, 0, 0));
        Painter painter(&g, 1.0f);
        page.paint(painter);
        g.Flush();
    }

    Gdiplus::Rect area(0, 0, 240, 160);
    Gdiplus::BitmapData data{};
    if (surface.LockBits(&area, Gdiplus::ImageLockModeRead, PixelFormat32bppARGB, &data) != Gdiplus::Ok) {
        CHECK(false);
        return;
    }
    const int sx = static_cast<int>(abs.x + 5.0f);
    const int sy = static_cast<int>(abs.y + abs.height * 0.5f);
    const BYTE* row = static_cast<const BYTE*>(data.Scan0) + static_cast<size_t>(sy) * static_cast<size_t>(data.Stride);
    const BYTE* pixel = row + static_cast<size_t>(sx) * 4u;
    const int b = pixel[0];
    const int g = pixel[1];
    const int r = pixel[2];
    const int a = pixel[3];
    surface.UnlockBits(&data);
    CHECK(a == 255);
    CHECK(std::abs(r - 96) <= 4);
    CHECK(std::abs(g - 150) <= 4);
    CHECK(std::abs(b - 220) <= 4);

    // Transparent background where nothing was painted.
    Gdiplus::Color corner;
    surface.GetPixel(0, 0, &corner);
    CHECK(corner.GetA() == 0);
}

class TextModel : public ItemModel {
public:
    explicit TextModel(std::vector<std::vector<std::wstring>> rows) : rows_(std::move(rows)) {}

    int rowCount() const override { return static_cast<int>(rows_.size()); }
    int columnCount() const override { return rows_.empty() ? 0 : static_cast<int>(rows_[0].size()); }
    std::wstring data(int row, int column, ItemRole role) const override
    {
        if (role != ItemRole::Display || row < 0 || row >= rowCount() || column < 0 || column >= columnCount()) {
            return std::wstring();
        }
        return rows_[static_cast<std::size_t>(row)][static_cast<std::size_t>(column)];
    }

private:
    std::vector<std::vector<std::wstring>> rows_;
};

class TallWidget : public Widget {
public:
    Size preferredSize() const override { return Size{ 180.0f, 300.0f }; }
};

void testScrollRange()
{
    ScrollRange range;
    CHECK(!range.scrollable());
    range.setViewportHeight(100.0f);
    range.setContentHeight(500.0f);
    CHECK(range.maxOffset() == 400.0f);
    CHECK(range.scrollable());
    range.scrollBy(150.0f);
    CHECK(range.offset() == 150.0f);
    range.scrollBy(1000.0f);
    CHECK(range.offset() == 400.0f);
    range.scrollBy(-1000.0f);
    CHECK(range.offset() == 0.0f);
    range.setOffset(400.0f);
    CHECK(std::fabs(range.thumbHeight(100.0f) - 24.0f) < 0.01f);
    CHECK(std::fabs(range.thumbTop(100.0f) - 76.0f) < 0.01f);

    range.setViewportHeight(100.0f);
    range.setContentHeight(500.0f);
    range.setOffset(0.0f);
    range.scrollToVisible(120.0f, 150.0f);
    CHECK(std::fabs(range.offset() - 50.0f) < 0.01f);
    range.scrollToVisible(400.0f, 420.0f);
    CHECK(range.offset() == 320.0f);
}

void testFormAndStackLayouts()
{
    Page page;
    page.setBounds(Rect{ 0.0f, 0.0f, 300.0f, 200.0f });
    page.setLayout(std::make_unique<FormLayout>(80.0f, 12.0f, 10.0f, Padding(10.0f)));
    Widget* label1 = page.add<Widget>();
    Widget* field1 = page.add<Widget>();
    Widget* label2 = page.add<Widget>();
    Widget* field2 = page.add<Widget>();
    Widget* full = page.add<Widget>();
    for (Widget* child : { label1, field1, label2, field2, full }) {
        child->setSize(40.0f, 20.0f);
    }
    page.applyLayout();
    CHECK(label1->bounds().x == 10.0f && label1->bounds().width == 80.0f && label1->bounds().y == 10.0f);
    CHECK(std::fabs(field1->bounds().x - 102.0f) < 0.01f);
    CHECK(std::fabs(field1->bounds().width - 188.0f) < 0.01f);
    CHECK(label2->bounds().y == 40.0f && field2->bounds().y == 40.0f);
    CHECK(std::fabs(full->bounds().x - 10.0f) < 0.01f && std::fabs(full->bounds().y - 70.0f) < 0.01f);
    CHECK(std::fabs(full->bounds().width - 280.0f) < 0.01f);

    Page stackPage;
    stackPage.setBounds(Rect{ 0.0f, 0.0f, 100.0f, 80.0f });
    auto stack = std::make_unique<StackLayout>(0);
    StackLayout* stackPtr = stack.get();
    stackPage.setLayout(std::move(stack));
    Widget* first = stackPage.add<Widget>();
    Widget* second = stackPage.add<Widget>();
    stackPage.applyLayout();
    CHECK(first->visible() && !second->visible());
    CHECK(first->bounds().width == 100.0f && first->bounds().height == 80.0f);
    stackPtr->setCurrentIndex(1);
    stackPage.applyLayout();
    CHECK(!first->visible() && second->visible());
    CHECK(second->bounds().width == 100.0f && second->bounds().height == 80.0f);
    CHECK(stackPtr->currentIndex() == 1 && stackPtr->count() == 2);
}

void testScrollArea()
{
    Page page;
    page.setBounds(Rect{ 0.0f, 0.0f, 200.0f, 100.0f });
    ScrollArea* area = page.add<ScrollArea>();
    area->setBounds(Rect{ 0.0f, 0.0f, 200.0f, 100.0f });
    Widget* content = area->setContent(std::make_unique<TallWidget>());
    CHECK(content != nullptr);
    CHECK(area->setContent(std::make_unique<TallWidget>()) == nullptr);
    page.applyLayout();

    CHECK(area->content() == content);
    CHECK(std::fabs(content->bounds().height - 300.0f) < 0.01f);
    CHECK(std::fabs(content->bounds().width - (200.0f - theme::tokens().scrollbarWidth)) < 0.01f);
    CHECK(content->bounds().y == 0.0f);

    Event wheel;
    wheel.type = EventType::Wheel;
    wheel.wheelDelta = -120;
    area->onWheel(wheel);
    CHECK(std::fabs(area->scrollOffset() - 96.0f) < 0.01f);
    CHECK(std::fabs(content->bounds().y + 96.0f) < 0.01f);
    area->scrollBy(1000.0f);
    CHECK(std::fabs(area->scrollOffset() - 200.0f) < 0.01f);
    area->scrollToTop();
    CHECK(area->scrollOffset() == 0.0f);
}

void testVirtualList()
{
    TextModel model({ { L"a" }, { L"b" }, { L"c" } });
    Page page;
    page.setBounds(Rect{ 0.0f, 0.0f, 200.0f, 80.0f });
    VirtualList* list = page.add<VirtualList>(&model);
    list->setBounds(Rect{ 0.0f, 0.0f, 200.0f, 80.0f });
    int selected = -1;
    int activated = -1;
    list->setOnSelectionChanged([&selected](int row) { selected = row; });
    list->setOnActivated([&activated](int row) { activated = row; });

    page.pointerDown(Point{ 20.0f, 40.0f });
    page.pointerUp(Point{ 20.0f, 40.0f });
    CHECK(list->selectedIndex() == 1 && selected == 1);

    page.keyDown(Key::Down, false, false, false);
    CHECK(list->selectedIndex() == 2 && selected == 2);
    page.keyDown(Key::Enter, false, false, false);
    CHECK(activated == 2);
    page.keyDown(Key::Home, false, false, false);
    CHECK(list->selectedIndex() == 0);
}

void testVirtualTable()
{
    TextModel model({ { L"b", L"2" }, { L"a", L"3" }, { L"c", L"1" } });
    Page page;
    page.setBounds(Rect{ 0.0f, 0.0f, 300.0f, 200.0f });
    VirtualTable* table = page.add<VirtualTable>(&model);
    table->setBounds(Rect{ 0.0f, 0.0f, 300.0f, 200.0f });
    table->setColumns({ { L"Name", 150.0f }, { L"Val", 150.0f } });
    int selected = -1;
    int sortColumn = -1;
    bool sortAscending = false;
    table->setOnSelectionChanged([&selected](int row) { selected = row; });
    table->setOnSortChanged([&sortColumn, &sortAscending](int column, bool ascending) {
        sortColumn = column;
        sortAscending = ascending;
    });

    // Click header column 0: ascending -> row 0 is source row 1 ("a").
    page.pointerDown(Point{ 20.0f, 15.0f });
    page.pointerUp(Point{ 20.0f, 15.0f });
    CHECK(sortColumn == 0 && sortAscending);

    page.pointerDown(Point{ 20.0f, 46.0f });
    page.pointerUp(Point{ 20.0f, 46.0f });
    CHECK(selected == 1 && table->selectedRow() == 1);

    // Click header again: descending -> top row becomes source row 2 ("c").
    page.pointerDown(Point{ 20.0f, 15.0f });
    page.pointerUp(Point{ 20.0f, 15.0f });
    CHECK(sortColumn == 0 && !sortAscending);
    page.pointerDown(Point{ 20.0f, 46.0f });
    page.pointerUp(Point{ 20.0f, 46.0f });
    CHECK(selected == 2 && table->selectedRow() == 2);
}

void testIconGrid()
{
    TextModel model({ { L"one" }, { L"two" }, { L"three" } });
    Page page;
    page.setBounds(Rect{ 0.0f, 0.0f, 300.0f, 200.0f });
    IconGrid* grid = page.add<IconGrid>(&model);
    grid->setBounds(Rect{ 0.0f, 0.0f, 300.0f, 200.0f });
    int selected = -1;
    grid->setOnSelectionChanged([&selected](int index) { selected = index; });

    CHECK(grid->columnCount() == 3);
    page.pointerDown(Point{ 10.0f, 10.0f });
    page.pointerUp(Point{ 10.0f, 10.0f });
    CHECK(grid->selectedIndex() == 0 && selected == 0);
    page.pointerDown(Point{ 110.0f, 10.0f });
    page.pointerUp(Point{ 110.0f, 10.0f });
    CHECK(grid->selectedIndex() == 1 && selected == 1);
    page.keyDown(Key::Right, false, false, false);
    CHECK(grid->selectedIndex() == 2);
}

void testTabsCalendarAndOthers()
{
    Page page;
    page.setBounds(Rect{ 0.0f, 0.0f, 400.0f, 300.0f });

    Tabs* tabs = page.add<Tabs>(std::vector<std::wstring>{ L"一", L"二", L"三" });
    tabs->setBounds(Rect{ 0.0f, 0.0f, 400.0f, 36.0f });
    int changedTab = -1;
    tabs->setOnChanged([&changedTab](int index) { changedTab = index; });
    const float tabsWidth = tabs->preferredSize().width;
    page.pointerDown(Point{ tabsWidth * 5.0f / 6.0f, 15.0f });
    page.pointerUp(Point{ tabsWidth * 5.0f / 6.0f, 15.0f });
    CHECK(tabs->selectedIndex() == 2 && changedTab == 2);
    page.keyDown(Key::Left, false, false, false);
    CHECK(tabs->selectedIndex() == 1 && changedTab == 1);

    Calendar* calendar = page.add<Calendar>(2026, 12);
    calendar->setBounds(Rect{ 0.0f, 40.0f, 300.0f, 260.0f });
    calendar->setToday(2026, 12, 22);
    calendar->setSelectedDate(2026, 12, 22);
    CHECK(calendar->hasSelection() && calendar->selectedYear() == 2026 && calendar->selectedMonth() == 12 &&
          calendar->selectedDay() == 22);
    int changedYear = 0;
    int changedMonth = 0;
    calendar->setOnMonthChanged([&changedYear, &changedMonth](int year, int month) {
        changedYear = year;
        changedMonth = month;
    });
    page.setFocus(calendar);
    page.keyDown(Key::Right, false, false, false);
    CHECK(calendar->year() == 2027 && calendar->month() == 1);
    CHECK(changedYear == 2027 && changedMonth == 1);

    NavList* nav = page.add<NavList>(std::vector<NavItem>{ { L"首页", L"" }, { L"设置", L"" } });
    nav->setBounds(Rect{ 0.0f, 0.0f, 160.0f, 72.0f });
    int navIndex = -1;
    nav->setOnChanged([&navIndex](int index) { navIndex = index; });
    page.pointerDown(Point{ 20.0f, 10.0f });
    page.pointerUp(Point{ 20.0f, 10.0f });
    CHECK(nav->selectedIndex() == 0 && navIndex == 0);
    page.keyDown(Key::Down, false, false, false);
    CHECK(nav->selectedIndex() == 1 && navIndex == 1);

    Toolbar* toolbar = page.add<Toolbar>();
    toolbar->addAction(L"刷新", L"M4 4 L20 20");
    toolbar->addSeparator();
    toolbar->addSpacer();
    CHECK(toolbar->children().size() == 3);
    CHECK(toolbar->preferredSize().height >= theme::tokens().toolbarHeight);

    ContextMenu contextMenu;
    contextMenu.setItems({ { L"复制", L"copy" } });
    CHECK(!contextMenu.openAt(Point{ 10.0f, 10.0f }));

    Empty empty(L"没有内容");
    CHECK(empty.preferredSize().height > 0.0f);

    Progress progress;
    progress.setValue(150.0);
    CHECK(progress.value() == 100.0);
    progress.setValue(-5.0);
    CHECK(progress.value() == 0.0);
    CHECK(!progress.indeterminate());

    platform::WindowManager manager;
    platform::WindowHost hostA(platform::WindowDesc{});
    platform::WindowHost hostB(platform::WindowDesc{});
    manager.registerWindow(L"a", &hostA);
    manager.registerWindow(L"b", &hostB);
    manager.registerWindow(L"none", nullptr);
    CHECK(manager.openCount() == 2);
    CHECK(manager.isOpen(L"a") && manager.find(L"a") == &hostA);
    manager.registerWindow(L"a", &hostB);
    CHECK(manager.openCount() == 2 && manager.find(L"a") == &hostB);
    manager.unregisterWindow(L"a");
    CHECK(!manager.isOpen(L"a") && manager.openCount() == 1);
    manager.unregisterWindow(L"b");
    CHECK(manager.openCount() == 0);
}

class CountingModel : public ItemModel {
public:
    CountingModel(int rows, int columns) : rows_(rows), columns_(columns) {}

    int rowCount() const override { return rows_; }
    int columnCount() const override { return columns_; }
    std::wstring data(int row, int column, ItemRole role) const override
    {
        if (role != ItemRole::Display) {
            return std::wstring();
        }
        ++calls_;
        return L"row-" + std::to_wstring(row) + L"-col-" + std::to_wstring(column);
    }
    int calls() const { return calls_; }
    void resetCalls() const { calls_ = 0; }

private:
    int rows_;
    int columns_;
    mutable int calls_ = 0;
};

void testTextEditModel()
{
    TextEdit edit;
    edit.setText(L"abc");
    CHECK(edit.text() == L"abc" && edit.caret() == 3 && !edit.hasSelection());
    edit.selectAll();
    CHECK(edit.hasSelection() && edit.selectedText() == L"abc");
    CHECK(edit.insert(L"XYZ"));
    CHECK(edit.text() == L"XYZ" && edit.caret() == 3);
    edit.setCaret(1);
    CHECK(edit.insert(L"-"));
    CHECK(edit.text() == L"X-YZ" && edit.caret() == 2);
    CHECK(edit.backspace());
    CHECK(edit.text() == L"XYZ" && edit.caret() == 1);
    CHECK(edit.deleteForward());
    CHECK(edit.text() == L"XZ" && edit.caret() == 1);
    CHECK(edit.moveCaretHorizontal(1, true));
    CHECK(edit.hasSelection() && edit.selectedText() == L"Z");
    CHECK(edit.insert(L"!"));
    CHECK(edit.text() == L"X!" && edit.caret() == 2);

    TextEdit limited;
    limited.setMaxLength(3);
    limited.setText(L"abcdef");
    CHECK(limited.text() == L"abc");
    CHECK(!limited.insert(L"z"));
    limited.setCaret(1);
    CHECK(limited.deleteForward());
    CHECK(limited.text() == L"ac");
    CHECK(limited.insert(L"1234"));
    CHECK(limited.text() == L"a1c");

    Page page;
    page.setBounds(Rect{ 0.0f, 0.0f, 240.0f, 80.0f });
    Input* input = page.add<Input>();
    input->setBounds(Rect{ 10.0f, 10.0f, 200.0f, 30.0f });
    page.setFocus(input);
    page.keyChar(L'a');
    page.keyChar(L'b');
    page.keyChar(L'c');
    CHECK(input->text() == L"abc");
    page.keyDown(Key::Left, false, true, false);
    page.keyChar(L'Z');
    CHECK(input->text() == L"abZ");
    page.keyDown(Key::Backspace, false, false, false);
    CHECK(input->text() == L"ab");
}

void testDpiRendering()
{
    const float scales[] = { 1.0f, 1.25f, 1.5f, 2.0f };
    Rect baseButton{};
    for (float scale : scales) {
        Page page;
        page.setBounds(Rect{ 0.0f, 0.0f, 260.0f, 140.0f });
        page.setLayout(std::make_unique<VBoxLayout>(8.0f, Padding(12.0f)));
        page.add<Label>(L"DPI 渲染", Label::TextType::Title);
        Button* primary = page.add<Button>(L"确定", Button::Kind::Primary);
        Checkbox* checkbox = page.add<Checkbox>(L"启用高 DPI 测试");
        (void)checkbox;
        page.applyLayout();

        const Rect abs = primary->absoluteBounds();
        if (baseButton.width <= 0.0f) {
            baseButton = abs;
        } else {
            CHECK(std::fabs(abs.x - baseButton.x) < 0.01f);
            CHECK(std::fabs(abs.y - baseButton.y) < 0.01f);
            CHECK(std::fabs(abs.width - baseButton.width) < 0.01f);
            CHECK(std::fabs(abs.height - baseButton.height) < 0.01f);
        }

        const int w = static_cast<int>(std::ceil(260.0f * scale));
        const int h = static_cast<int>(std::ceil(140.0f * scale));
        Gdiplus::Bitmap surface(w, h, PixelFormat32bppARGB);
        {
            Gdiplus::Graphics g(&surface);
            g.Clear(Gdiplus::Color(0, 0, 0, 0));
            g.ScaleTransform(scale, scale);
            Painter painter(&g, scale);
            page.paint(painter);
            g.Flush();
        }

        Gdiplus::Rect area(0, 0, w, h);
        Gdiplus::BitmapData data{};
        CHECK(surface.LockBits(&area, Gdiplus::ImageLockModeRead, PixelFormat32bppARGB, &data) == Gdiplus::Ok);
        if (data.Scan0 == nullptr) {
            continue;
        }
        int minX = w;
        int minY = h;
        int maxX = -1;
        int maxY = -1;
        int painted = 0;
        for (int y = 0; y < h; ++y) {
            const BYTE* row = static_cast<const BYTE*>(data.Scan0) + static_cast<size_t>(y) * static_cast<size_t>(data.Stride);
            for (int x = 0; x < w; ++x) {
                const BYTE* p = row + static_cast<size_t>(x) * 4u;
                if (p[3] > 0) {
                    ++painted;
                }
                if (p[3] > 240 && std::abs(static_cast<int>(p[2]) - 96) <= 8 &&
                    std::abs(static_cast<int>(p[1]) - 150) <= 8 && std::abs(static_cast<int>(p[0]) - 220) <= 8) {
                    minX = std::min(minX, x);
                    minY = std::min(minY, y);
                    maxX = std::max(maxX, x);
                    maxY = std::max(maxY, y);
                }
            }
        }
        surface.UnlockBits(&data);
        CHECK(painted > 0);
        CHECK(maxX >= minX && maxY >= minY);
        if (maxX >= minX && maxY >= minY) {
            CHECK(std::fabs(static_cast<float>(minX) - abs.x * scale) <= 4.0f);
            CHECK(std::fabs(static_cast<float>(minY) - abs.y * scale) <= 4.0f);
            CHECK(std::fabs(static_cast<float>(maxX + 1) - abs.right() * scale) <= 4.0f);
            CHECK(std::fabs(static_cast<float>(maxY + 1) - abs.bottom() * scale) <= 4.0f);
            const int buttonPixels = (maxX - minX + 1) * (maxY - minY + 1);
            CHECK(painted > buttonPixels);
        }
        Gdiplus::Color corner;
        surface.GetPixel(0, 0, &corner);
        CHECK(corner.GetA() == 0);
    }
}

void testVirtualTableLarge()
{
    CountingModel model(50000, 3);
    Page page;
    page.setBounds(Rect{ 0.0f, 0.0f, 520.0f, 360.0f });
    VirtualTable* table = page.add<VirtualTable>(&model);
    table->setBounds(Rect{ 0.0f, 0.0f, 520.0f, 360.0f });
    table->setColumns({ { L"名称", 160.0f }, { L"路径", 0.0f }, { L"大小", 100.0f } });
    page.applyLayout();

    Gdiplus::Bitmap surface(520, 360, PixelFormat32bppARGB);
    auto renderFrame = [&]() {
        Gdiplus::Graphics g(&surface);
        g.Clear(Gdiplus::Color(0, 0, 0, 0));
        Painter painter(&g, 1.0f);
        page.paint(painter);
        g.Flush();
    };

    model.resetCalls();
    renderFrame();
    const int visibleCalls = model.calls();
    CHECK(visibleCalls > 0);
    CHECK(visibleCalls < 150);

    constexpr int kFrames = 30;
    const auto start = std::chrono::steady_clock::now();
    for (int i = 0; i < kFrames; ++i) {
        renderFrame();
    }
    const auto elapsed = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
    const double avgMs = elapsed / static_cast<double>(kFrames);
    std::printf("perf: VirtualTable 50000 rows, visible data reads/frame=%d, avg paint=%.2f ms\n", visibleCalls, avgMs);
    CHECK(avgMs < 100.0);

    page.setFocus(table);
    page.keyDown(Key::End, false, false, false);
    CHECK(table->selectedRow() == 49999);
    model.resetCalls();
    renderFrame();
    const int bottomCalls = model.calls();
    CHECK(bottomCalls > 0);
    CHECK(bottomCalls < 150);
}

} // namespace

class HandledPage : public Page {
public:
    HandledPage() { setBounds(Rect{ 0.0f, 0.0f, 200.0f, 120.0f }); }
    void onMouseDown(Event& event) override { event.handled = true; }
};

void testPageHandledPointerDown()
{
    Page plain;
    plain.setBounds(Rect{ 0.0f, 0.0f, 200.0f, 120.0f });
    CHECK(!plain.pointerDown(Point{ 50.0f, 50.0f }));

    HandledPage handled;
    // An event consumed by the page itself must be reported as handled so WindowHost
    // does not also start a window drag (e.g. resizing from a corner grip).
    CHECK(handled.pointerDown(Point{ 50.0f, 50.0f }));
}

void testPageCancelPress()
{
    Page page;
    page.setBounds(Rect{ 0.0f, 0.0f, 200.0f, 120.0f });
    auto* button = page.add<Button>(L"Click");
    button->setBounds(Rect{ 10.0f, 10.0f, 100.0f, 30.0f });
    int clicks = 0;
    button->setOnClicked([&clicks] { ++clicks; });

    CHECK(page.pointerDown(Point{ 20.0f, 20.0f }));
    page.cancelPress(); // a window drag won the gesture
    page.pointerUp(Point{ 20.0f, 20.0f });
    CHECK(clicks == 0);

    CHECK(page.pointerDown(Point{ 20.0f, 20.0f }));
    page.pointerUp(Point{ 20.0f, 20.0f });
    CHECK(clicks == 1);
}

int main()
{
    platform::GdiplusSession session;
    if (!session.ok()) {
        std::printf("FAIL: GDI+ session could not start\n");
        return 1;
    }
    testGeometry();
    testTokens();
    testBoxLayout();
    testGridLayout();
    testHitTestTransparency();
    testClickFocusAndKeyboard();
    testLabelsAndPreferredSizes();
    testRenderPixels();
    testScrollRange();
    testFormAndStackLayouts();
    testScrollArea();
    testVirtualList();
    testVirtualTable();
    testIconGrid();
    testTabsCalendarAndOthers();
    testTextEditModel();
    testDpiRendering();
    testVirtualTableLarge();
    testPageHandledPointerDown();
    testPageCancelPress();
    if (gFailures == 0) {
        std::printf("ui_tests: all checks passed\n");
        return 0;
    }
    std::printf("ui_tests: %d check(s) failed\n", gFailures);
    return 1;
}