#include <algorithm>
#include <cmath>
#include <iostream>
#include <filesystem>
#include <optional>
#include <set>
#include <vector>
#include <sys/stat.h>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <iomanip>
#include <string>
#include <utility>
#include <ncurses.h>

#include "layout.hpp"
struct Frame;
namespace fs = std::filesystem;

enum class NodeType { File, Directory, Symlink, Other};
enum class SortKey { Size, Name};

struct Node {
    std::string name;
    NodeType type = NodeType::Other;
    std::uintmax_t size = 0;
    bool unreadable = false;
    std::vector<Node> children;
};

using FileId = std::pair<dev_t, ino_t>; // dev_t holds an id of where ti is and ino_t data type
using SeenSet = std::set<FileId>;

struct Options {
    fs::path path;
    int maxDepth = 1;
    SortKey sort = SortKey::Size;
    bool interactive = false;
};

//scanning

Node scan(const fs::path& path, SeenSet& seen) {
    Node node;
    node.name = path.filename().empty() ? path.string() : path.filename().string();
    struct stat st {};
    if (::lstat(path.c_str(), &st) != 0) {
        node.unreadable = true;
        return node;
    }
    if (S_ISDIR(st.st_mode)) node.type = NodeType::Directory;
    else if (S_ISLNK(st.st_mode)) node.type = NodeType::Symlink;
    else if (S_ISREG(st.st_mode)) node.type = NodeType::File;

    node.size = static_cast<std::uintmax_t>(st.st_blocks) * 512;
    if (!S_ISDIR(st.st_mode) && st.st_nlink > 1) {
        FileId id{st.st_dev, st.st_ino};
        if (!seen.insert(id).second) {
            node.size = 0;
        }
    }
    if (S_ISDIR(st.st_mode)) {
        std::error_code ec;
        fs::directory_iterator it(path,ec);
        if (ec) {
            std::cerr << "Warning: cannot open '" << path.string() << "': " << ec.message() << "\n";
            node.unreadable = true;
            return node;
        }
        const fs::directory_iterator end;
        for (; it != end; it.increment(ec)) {
            if (ec) {
                std::cerr << "Warning: error iterating in '" << path.string() << "': " << ec.message() << "\n";
                ec.clear();
                continue;
            }
            Node child = scan(it->path(), seen);
            node.size += child.size;
            node.children.push_back(std::move(child));
        }
    }
    return node;
}
// cli

void printUsage(const char* prog) {
    std::cerr << "Usage: " << prog << "[-d N | --depth N] [-s size|name | --sort size|name] <path>\n";
}
std::optional<Options> parseArgs(int argc, char* argv[]) { //return struct or nothing
    Options opt;
    bool havePath = false;

    for (int i = 1 ; i < argc ; ++i) {
        std::string arg = argv[i];
        if (arg == "-d"|| arg == "--depth") {
            if (i + 1 >= argc) {
                std::cerr << "Error: " << arg << " needs a value\n";
                return std::nullopt;
            }
            std::string value = argv[++i];
            std::size_t pos = 0;
            try {
                opt.maxDepth = std::stoi(value, &pos);
            } catch (const std::exception&) {
                std::cerr << "Error: invalid depth '" << argv[i] << "'\n";
                return std::nullopt;
            }
            if (pos != value.size() || opt.maxDepth < 0) {
                std::cerr << "Error: depth must be >= 0\n";
                return std::nullopt;
            }
        }
        else if (arg == "-s" || arg == "--sort") {
            if (i + 1 >= argc) {
                std::cerr << "Error: " << arg << " needs a value\n";
                return std::nullopt;
            }
            std::string value = argv[++i];
            if (value == "size") {
                opt.sort = SortKey::Size;
            } else if (value == "name") {
                opt.sort = SortKey::Name;
            } else {
                std::cerr << "Error: unknown option '" << arg << "'\n";
                return std::nullopt;
            }
        } else if (arg == "-i" || arg == "--interactive") {
            opt.interactive = true;
        }
        else if (!arg.empty() && arg[0] == '-') {
            std::cerr << "Error: unknown option '" << arg << "'\n";
            return std::nullopt;
        } else if (!arg.empty()) {
            opt.path = arg;
            havePath = true;
        } else {
            std::cerr << "Error: path cannot be empty\n";
            return std::nullopt;
        }
    }
    if (!havePath) {
        std::cerr << "Error: missing path\n";
        return std::nullopt;
    }
    return opt;
}


std::string humanSize(std::uintmax_t bytes) {
    const char* units[] = {"B","K","M","G","T","P"};
    double value = static_cast<double>(bytes);
    int unit = 0;
    while (value >= 1024.0 && unit < 5) {
        value /= 1024;
        ++unit;
    }
    char buf[32];
   if (unit > 0 && value < 10) {
       std::snprintf(buf,sizeof buf, "%.1f%s", std::ceil(value * 10) / 10 , units[unit]);
   } else {
       std::snprintf(buf, sizeof buf , "%.0f%s", std::ceil(value), units[unit]);
   }
    return buf;
}

void sortTree(Node& node, SortKey key) {
    std::sort(node.children.begin(), node.children.end(), [key](const Node& a,const Node& b) {
        if (key == SortKey::Size) {
            if (a.size != b.size)
                return a.size > b.size;
            return a.name < b.name;
        }
        return a.name < b.name;
    });
    for (Node& c : node.children) sortTree(c,key);
}
std::string makeBar(double fraction, int width) {
    int filled = static_cast<int>(std::lround(fraction * width));
    filled = std::clamp(filled,0,width);
    return "[" + std::string(filled,'#') + std::string(width - filled, ' ') + "]";
}
void printTree(const Node& node, int depth, int maxDepth) {
    if (depth >= maxDepth) return;
    for (const Node& c : node.children) {
        double frac = node.size == 0 ? 0.0 : static_cast<double>(c.size) / static_cast<double>(node.size);
        std::cout << std::string(depth * 2, ' ') << std::setw(8) << humanSize(c.size) << ' ' << std::fixed
        << std::setprecision(1) << std::setw(5) << frac * 100 << "% "
        << makeBar(frac,20) << ' '
        << c.name << (c.type == NodeType::Directory ? "/" : "")
        << (c.unreadable ? " [incomplete]" : "") << "\n";
        printTree(c,depth + 1, maxDepth);
    }
}

// UI
class Terminal {
public:
    Terminal() {
        std::setlocale(LC_ALL,"");
        initscr();
        cbreak();
        noecho();
        keypad(stdscr,TRUE);
        curs_set(0);
    }
    ~Terminal() {
        endwin();
    }
    Terminal(const Terminal&) = delete;
    Terminal& operator=(const Terminal&) = delete;
};

struct Frame {
    const Node* node;
    int selected = 0;
    int top = 0;
};
std::string currentPath(const std::vector<Frame>& stack, const std::string& rootPath) {
    std::string p = rootPath;
    for (std::size_t i = 1; i < stack.size(); ++i) {
        p += "/" + stack[i].node->name;
    }
    return p;
}
std::string formatRow(const Node& c, std::uintmax_t parentSize) {
    double frac = parentSize == 0 ? 0.0 : static_cast<double>(c.size) / static_cast<double>(parentSize);
    char head[64];
    std::snprintf(head, sizeof head, "%8s %5.1f%% ", humanSize(c.size).c_str(), frac * 100);
    return std::string(head) + makeBar(frac,20) + " " + c.name + (c.type == NodeType::Directory ? "/" : "") + (c.unreadable ? " [incomplete]" : "");
}
void adjustScroll(Frame& f, int visible) {
    if (f.selected < f.top) f.top = f.selected;
    if (f.selected >= f.top+visible) f.top = f.selected - visible + 1;
}
void drawFrame(const std::vector<Frame>& stack, const std::string& rootPath, int rows, int cols) {
    const Frame& f = stack.back();
    const Node& dir = *f.node;
    const auto& kids = dir.children;
    int visible = std::max(1,rows -2);

    erase();
    std::string header = currentPath(stack,rootPath) + " " + humanSize(dir.size) + (dir.unreadable ? " [incomplete]" : "");
    attron(A_BOLD);
    mvaddnstr(0,0, header.c_str(), cols - 1);
    attroff(A_BOLD);

    if (kids.empty()) mvaddnstr(1,2,"(empty)",cols - 3);

    for (int row = 0 ; row < visible ; ++row) {
        int idx = f.top + row;
        if (idx >= static_cast<int>(kids.size())) {
            break;
        }
        std::string line = formatRow(kids[idx],dir.size);
        if (static_cast<int>(line.size()) < cols) {
            line.append(cols - line.size(), ' ');
        }
        if (idx == f.selected) {
            attron(A_REVERSE);
        }
        mvaddnstr(1 + row, 0, line.c_str(), cols - 1);
        attroff(A_REVERSE);
    }
    char pos[48];
    std::snprintf(pos, sizeof pos, " [%d/%d]", kids.empty() ? 0 : f.selected + 1, static_cast<int>(kids.size()));
    std::string footer = std::string("Up/Down move PgUp/PgDn Enter open Backspace up q quit") + pos;
    mvaddnstr(rows - 1, 0, footer.c_str(), cols - 1);
}
int pairFor(NodeType t, std::size_t index) {
    return  1+ static_cast<int>(t) * 2 + static_cast<int>(index % 2);
}

void initColors() {
    if (!has_colors()) return;
    start_color();
    use_default_colors();
    const short bg[4][2] = {{COLOR_GREEN, COLOR_CYAN}, {COLOR_BLUE, COLOR_MAGENTA},{COLOR_YELLOW,COLOR_WHITE},{COLOR_RED,COLOR_RED}};
    for (int t = 0 ; t < 4; t++) {
        for (int s = 0 ; s < 2; ++s) {
            init_pair(1 + t * 2 + s, COLOR_WHITE, bg[t][s]);
        }
    }
}
int findPlaced(const std::vector<Placed>& placed, std::size_t id) {
    for (std::size_t  i = 0; i < placed.size(); ++i) {
        if (placed[i].id == id && placed[i].rect.w > 0 && placed[i].rect.h > 0) {
            return static_cast<int>(i);
        }
    }
    return  -1;
};
// treemap

void drawTreemap(const std::vector<Frame>& stack, const std::string& rootPath, const std::vector<Placed>& placed, int selectedPlaced, int rows, int cols) {
    const Frame& f = stack.back();
    const Node& dir = *f.node;
    const int top = 1;
    erase();
    std::string header = currentPath(stack, rootPath) + " " + humanSize(dir.size) + (dir.unreadable ? " [incomplete]" : "");
    attron(A_BOLD);
    mvaddnstr(0,0,header.c_str(), cols - 1);
    attroff(A_BOLD);
    if (placed.empty()) {
        mvaddnstr(1,2,"(empty)", cols - 3);
    }
    for (std::size_t n = 0; n < placed.size(); ++n) {
        const RectI& r = placed[n].rect;
        if (r.w <= 0 || r.h <= 0) continue;
        const Node& c = dir.children[placed[n].id];
        const int gapX = r.w > 2 ? 1 : 0;
        const int gapY = r.h > 3 ? 1 : 0;
        const int w = r.w - gapX, h =  r.h - gapY;

        int attrs = static_cast<int>(COLOR_PAIR(pairFor(c.type, n)) | A_BOLD);
        if (static_cast<int>(n) == selectedPlaced) {
            attrs |= A_REVERSE;
        }
        attron(attrs);
            const std::string blank(w,' ');
            for (int row = 0 ; row < h; ++row) {
                mvaddnstr(top + r.y + row, r.x, blank.c_str(), w);
            }
        if (w >= 5) {
            std::string label = c.name + (c.type == NodeType::Directory ? "/" : "");
            mvaddnstr(top + r.y, r.x + 1, label.c_str(), w - 2);
            if ( h >= 2) {
                double pct = dir.size == 0 ? 0.0 : 100.0 * c.size / dir.size;
                char buf[48];
                std::snprintf(buf,sizeof buf, "%s %.0f%%", humanSize(c.size).c_str(), pct);
                mvaddnstr(top + r.y + 1, r.x + 1, buf, w - 2);
            }
        }
        attroff(attrs);
    }
    if (selectedPlaced >= 0) {
        const Node& c = dir.children[placed[selectedPlaced].id];
        char pct[16];
        std::snprintf(pct, sizeof pct, "%.1f", dir.size == 0 ? 0.0 : 100.0 * c.size / dir.size);
        std::string info = c.name + (c.type == NodeType::Directory ? "/" : "") + " " + humanSize(c.size) + " " + pct + "% of this folder" + (c.unreadable ? " [incomplete]" : "");
        attron(A_BOLD);
        mvaddnstr(rows - 2, 0 , info.c_str(), cols - 1);
        attroff(A_BOLD);
    }
    const char* names[] = {"file", "dir","link","other"};
    int x = 0;
    for (int t = 0; t < 4 ; ++t) {
        attron(COLOR_PAIR(1 + t * 2));
        mvaddstr(rows - 1, x , " ");
        attroff(COLOR_PAIR(1 + t * 2));
        mvprintw(rows - 1, x + 3, "%s",names[t]);
        x+= 3 + static_cast<int>(std::strlen(names[t])) + 2;
    }
    if (cols - x - 2 > 0) {
        mvaddnstr(rows -1, x+ 1, "Tab list  arrows move  Enter open  Backspace up  q quit", cols - x - 2);
    }
}
int moveSelection(const std::vector<Placed>& placed, int cur, int dx, int dy) {
    const RectI& a = placed[cur].rect;
    double ax = a.x + a.w / 2.0, ay = (a.y + a.h /2.0) * 2.0;
    int best = cur;
    double bestScore = 1e18;
    for (int i = 0 ; i < static_cast<int>(placed.size()); ++i) {
        if (i == cur) continue;
        const RectI& b = placed[i].rect;
        if (b.w <= 0 || b.h <= 0) continue;
        double bx = b.x + b.w / 2.0, by = (b.y + b.h / 2.0) * 2.0;
        double ddx = bx - ax , ddy = by - ay;
        double along = ddx * dx + ddy * dy;
        if (along <= 0) continue;
        double across = std::abs(dx != 0 ? ddy : ddx);
        double score = along + 2.0 * across;
        if (score < bestScore) {
            bestScore = score;
            best = i;
        }
    }
    return best;
}
void runTui(const Options& opts) {
    SeenSet seen;
    Node root = scan(opts.path,seen);
    sortTree(root, opts.sort);
    Terminal session;
    initColors();
    const std::string rootPath = opts.path.string();
    std::vector<Frame> stack;
    stack.push_back(Frame{&root, 0, 0});
    bool treemap = false;
    while (true) {
        int rows , cols;
        getmaxyx(stdscr, rows,  cols);
        int visible = std::max(1, rows - 2);
        const int th = std::max(1, rows - 3);
        std::vector<Placed> placed;
        int sel = -1;
        if (treemap) {
            Frame& cur = stack.back();
            std::vector<Weighted> items;
            for (std::size_t i = 0; i < cur.node->children.size(); ++i) {
                items.push_back({i,static_cast<double>(cur.node->children[i].size)});
            }
            placed = layoutTreemap(items,cols,th);
            sel = findPlaced(placed,static_cast<std::size_t>(cur.selected));
            if (sel < 0 && !placed.empty()) {
                sel = 0;
                cur.selected = static_cast<int>(placed[0].id);
            }
            drawTreemap(stack,rootPath,placed,sel,rows,cols);
        }else {
            adjustScroll(stack.back(),visible);
            drawFrame(stack,rootPath,rows,cols);
        }

        int ch = getch();
        Frame& f = stack.back();
        const auto& kids = f.node->children;
        int count = static_cast<int>(kids.size());
        auto moveTree = [&](int dx, int dy) {
            if (sel >= 0) {
                int next = moveSelection(placed,sel,dx,dy);
                f.selected = static_cast<int>(placed[next].id);
            }
        };
        switch (ch) {
            case 'q':
                return;
            case '\t':
                treemap = !treemap;
                break;
            case KEY_UP:
                if (treemap) {
                    moveTree(0, -1);
                }else if (f.selected > 0) {
                    --f.selected;
                }
                break;
            case KEY_DOWN:
                if (treemap) {
                    moveTree(0, +1);
                }else  if (f.selected + 1 < count) {
                    ++f.selected;
                }
                break;
            case KEY_LEFT:
                if (treemap) {
                    moveTree(-1,0);
                }
                break;
            case KEY_RIGHT:
                if (treemap) {
                    moveTree(+1,0);
                }
                break;
            case KEY_HOME:
                f.selected = 0;
                break;
            case KEY_END:
                f.selected = std::max(0,count - 1);
                break;
            case KEY_NPAGE:
                f.selected = std::min(f.selected + visible, std::max(0,count - 1));
                break;
            case KEY_PPAGE:
                f.selected = std::max(0,f.selected - visible);
                break;
            case '\n': case KEY_ENTER:
                if (count > 0 && kids[f.selected].type == NodeType::Directory) {
                    stack.push_back(Frame{&kids[f.selected],0,0});
                }
                break;
            case '\b': case KEY_BACKSPACE:
                if (stack.size() > 1) {
                    stack.pop_back();
                }
                break;
            case KEY_RESIZE:
                break;
        }
    }

}

int main(int argc, char* argv[]) {
    auto opts = parseArgs(argc,argv);
    if (!opts) {
        printUsage(argv[0]);
        return 1;
    }
    std::error_code ec;
    if (!fs::exists(opts->path, ec)) {
        std::cerr << "Error: cannot access '" << opts->path.string() << "': " << (ec ? ec.message() : "no such path") << "\n";
        return 1;
    }
    if (opts->interactive) {
        runTui(*opts);
        return 0;
    }

    SeenSet seen;
    Node root = scan(opts->path, seen);
    sortTree(root,opts->sort);

    std::cout << humanSize(root.size) << " " << opts->path.string() << (root.unreadable ? " [incomplete]" : "") << "\n";
    printTree(root,0,opts->maxDepth);
    return 0;
}
