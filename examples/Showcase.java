import static megui.UI.*;

import java.nio.file.Path;
import java.util.Comparator;
import java.util.List;
import java.util.Map;
import java.util.Set;
import java.util.stream.IntStream;

/**
 * Every kind of control, with docking and effects.
 * Render to a file with: --shot out.png --theme violet --page 1
 */
public class Showcase {
    enum Page {
        ORDERS("Orders", "list"), PRODUCT("Product", "sliders"), WAREHOUSE("Warehouse", "layers");
        final String label, icon;
        Page(String label, String icon) { this.label = label; this.icon = icon; }
    }
    enum Shipping {
        STANDARD, EXPRESS, PICKUP;
        @Override public String toString() { return name().charAt(0) + name().substring(1).toLowerCase(); }
    }
    record Order(String id, String customer, double total, String state) {}

    static final List<Order> ORDERS = List.of(
        new Order("#4821", "Ada Moreno", 128.50, "Paid"), new Order("#4820", "Jonas Weber", 42.00, "Shipped"),
        new Order("#4819", "Mina Park", 310.25, "Paid"), new Order("#4818", "Omar Haddad", 18.90, "Refunded"),
        new Order("#4817", "Lena Novak", 76.40, "Shipped"), new Order("#4816", "Theo Martin", 94.10, "Waiting"));
    static final Map<String, Level> LEVELS = Map.of("Paid", Level.SUCCESS, "Shipped", Level.INFO, "Refunded", Level.ERROR, "Waiting", Level.WARNING);
    static final double[] SALES = IntStream.range(0, 60).mapToDouble(i -> 40 + i * 0.9 + 12 * Math.sin(i * 0.35) + 5 * Math.sin(i * 1.3)).toArray();
    static final double[] WEEK = {42, 55, 48, 71, 66, 88, 93};

    static Page page = Page.ORDERS;
    static Shipping shipping = Shipping.EXPRESS;
    static int tab, selected = 2, stock = 140, shelf = 3, frame;
    static String find = "", name = "Desk lamp", notes = "Warm light, brass arm.\nShips in recycled packaging.";
    static boolean listed = true, featured = true, gift, discount = true, console = true;
    static double price = 48, percent = 15;
    static Range weight = new Range(1.2, 3.4);
    static Set<String> channels = Set.of("Web", "Store");
    static Rgba tint = new Rgba(0.96, 0.45, 0.62, 1);

    static void orders() {
        row(3, () -> {
            stat("Revenue", "$8,204", "+12%", Level.SUCCESS, SALES);
            stat("Orders", 164, "+9", Level.SUCCESS, WEEK);
            stat("Returns", "2.1%", "+0.3%", Level.WARNING, 3, 2, 2.4, 1.8, 2, 1.7, 2.1);
        });
        card("Revenue", "chart", () -> plotLine("sales", SALES, 140));
        table("orders", List.of("Order", "Customer", "Total", "Status"), 0, sort -> {
            Comparator<Order> by = switch (sort.column()) {
                case 1 -> Comparator.comparing(Order::customer);
                case 2 -> Comparator.comparingDouble(Order::total);
                case 3 -> Comparator.comparing(Order::state);
                default -> Comparator.comparing(Order::id).reversed();
            };
            for (Order o : ORDERS.stream().sorted(sort.descending() ? by.reversed() : by).toList()) {
                int index = ORDERS.indexOf(o);
                if (tableRow(index == selected)) selected = index;
                cell(o.id());
                cell(o.customer());
                cell("$%.2f".formatted(o.total()));
                cell(o.state(), LEVELS.get(o.state()));
            }
        });
    }

    static void product() {
        columns(2, () -> {
            card("Details", "edit", () -> {
                name = input("Name", name, "Product name");
                price = number("Price", price, 1, 0, 10_000, "$%.0f");
                stock = sliderInt("In stock", stock, 0, 500);
                weight = range("Weight", weight, 0, 10, "%.1f kg");
                tint = color("Color", tint);
            });
            card("Notes", "file", () -> notes = textArea("notes", notes, 110));
            nextColumn();
            card("Selling", "globe", () -> {
                listed = toggle("Listed in the shop", listed);
                featured = toggle("Featured", featured);
                settings(() -> shelf = sliderInt("Position", shelf, 1, 12));
                gift = checkbox("Gift wrapping", gift);
                channels = multiCombo("Channels", channels, List.of("Web", "Store", "Phone"));
                shipping = combo("Shipping", shipping);
            });
            discount = cardToggle("Discount", "star", discount, () -> percent = slider("Percent off", percent, 0, 60, "%.0f%%"));
            row(2, () -> {
                if (button("Publish", Style.ACCENT, "check")) {
                    toast(Level.SUCCESS, "Published", name + " is live.");
                    burst("confetti");
                }
                effect("shine");
                if (button("Delete", Style.DANGER, "trash")) openModal("delete");
            });
        });
        modal("delete", "Delete this product?", () -> {
            muted("You can restore it for 30 days.");
            row(2, () -> { if (button("Cancel") | button("Delete", Style.DANGER)) closePopup(); });
        });
    }

    static void warehouse() {
        dock("main", () -> {
            dockPanel("Floor", "layers", Side.CENTER, 0.5, () -> {
                Item area = item("floor", 0, 250);
                double grow = animate("grow", 1, 0.9, Ease.BACK), w = area.width() / 12, h = area.height() / 7;
                for (int i = 0; i < 84; i++) {
                    double x = area.x() + i % 12 * w, y = area.y() + i / 12 * h, full = 0.5 + 0.5 * Math.sin(i * 1.7 + i / 12);
                    boolean hot = full > 0.93;
                    emission(hot ? 0.5 + 0.5 * pulse(1.6) : 0);
                    drawRect(x + 3, y + 3, (w - 6) * grow, (h - 6) * grow, 5, 0xF4739F00 | (int) (hot ? 255 : 30 + 130 * full));
                }
                emission(-1);
                muted("Bright shelves are almost full.");
            });
            dockPanel("Items", "list", Side.LEFT, 0.28, () -> list("items", 0, 250_000, 30, i -> { if (selectable("Item %,d".formatted(i + 1), i == shelf)) shelf = i; }));
            dockPanel("Capacity", "chart", Side.RIGHT, 0.28, () -> {
                gauge("Space used", "71%", 0.71);
                progress("Incoming", 0.38);
                progress("Outgoing", 0.82);
            });
            console = dockPanelClosable("Activity", "terminal", console, Side.BOTTOM, 0.26, () -> log("log", 0, () -> {
                logLine(Level.INFO, "09:14:02", "Pallet 38 arrived");
                logLine(Level.WARNING, "09:14:05", "Shelf C4 is almost full");
                logLine(Level.SUCCESS, "09:14:09", "Order #4820 left the building");
            }));
        });
    }

    static String option(String[] args, String key, String otherwise) {
        int i = List.of(args).indexOf(key);
        return i < 0 || i + 1 >= args.length ? otherwise : args[i + 1];
    }

    public static void main(String[] args) {
        String shot = option(args, "--shot", null);
        page = Page.values()[Integer.parseInt(option(args, "--page", "0"))];
        App app = app("MeGUI for Java", 1100, 760).systemFrame();
        if (shot != null) app.hidden();
        app.run(() -> {
            if (frame == 0) {
                theme(option(args, "--theme", "rose"));
                bloom(0.6);
                pageMotion(Motion.UP);
            }
            if (shot != null && frame == 60) screenshot(Path.of(shot));
            if (shot != null && frame == 61) quit();
            frame++;

            background(option(args, "--back", "aurora"));
            window("Showcase", 960, 660, () -> {
                sidebar(() -> {
                    brand("NOVA", "MeGUI for Java", "planet");
                    navGroup("Shop");
                    for (Page p : Page.values()) page = nav(p.label, p.icon, page, p);
                    sidebarBottom();
                    profile("taithedev", "Pro plan");
                });
                header(() -> {
                    if (page == Page.ORDERS) tab = tabs("tab", tab, List.of("Today", "Week", "Month"));
                    else title(page.label);
                    headerRight();
                    find = search("search", find, "Search settings");
                    if (windowControls()) quit();
                });
                filter(find);
                content(() -> { switch (page) { case ORDERS -> orders(); case PRODUCT -> product(); case WAREHOUSE -> warehouse(); } });
                filter("");
                footer("Nova Studio", "Draw calls: " + stats().drawCalls() + "  |  Primitives: " + stats().primitives());
            });
        });
    }
}
