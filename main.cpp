#include <algorithm>
#include <iostream>
#include <filesystem>
#include <set>
#include <vector>
#include <sys/stat.h>
namespace fs = std::filesystem;

enum class NodeType { File, Directory, Symlink, Other};

struct Node {
    std::string name;
    NodeType type = NodeType::Other;
    std::uintmax_t size = 0;
    bool unreadable = false;
    std::vector<Node> children;
};

using FileId = std::pair<dev_t, ino_t>; // dev_t holds an id of where ti is and ino_t data type
using SeenSet = std::set<FileId>;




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

    node.size = st.st_size;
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

std::string humanSize(std::uintmax_t bytes) {
    const char* units[] = {"B","K","M","G","T","P"};
    double value = static_cast<double>(bytes);
    int unit = 0;
    while (value >= 1024.0 && unit < 5) {
        value /= 1024;
        ++unit;
    }
    char buf[32];
    std::snprintf(buf, sizeof buf, "%.1f%s",value,units[unit]);
    return buf;
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " <directory>\n";
        return 1;
    }
    SeenSet seen;
    Node root = scan(argv[1],seen);
    std::sort(root.children.begin(), root.children.end(),[](const Node& a, const Node&b){return a.size < b.size;});
    std::cout << humanSize(root.size) << "    " << argv[1] << "\n";

    for (const Node& c : root.children) {
        std::cout << std::setw(8) << humanSize(c.size) << " " << c.name << (c.type == NodeType::Directory ? "/" : "") << (c.unreadable ? " [incomplete]" : "") << "\n";
    }
    return 0;
}

// void walk(const fs::path& dir) {
//     std::error_code ec;
//     fs::directory_iterator it(dir, ec);
//
//     if (ec) {
//         std::cerr << "Warning: cannot open '" << dir.string() << "': " << ec.message() << "\n";
//         return;
//     }
//     const fs::directory_iterator end;
//     for (; it != end ; it.increment(ec)) {
//         if (ec) {
//             std::cerr << "Warning: error iterating inside '" << dir.string() << "': " << ec.message() << '\n';
//             ec.clear();
//             continue;
//         }
//         const fs::directory_entry& entry = *it;
//         std::error_code sym_ec;
//         if (entry.is_symlink(sym_ec)) {
//             continue;
//         }
//         std::error_code type_ec;
//         if (entry.is_directory(type_ec)) {
//             walk(entry.path());
//         } else if (entry.is_regular_file(type_ec)) {
//             std::error_code size_ec;
//             auto sz = entry.file_size(size_ec);
//             if (size_ec) {
//                 std::cerr << "Warning: cannot read size of '" << entry.path().string() << "': " << size_ec.message() << "\n";
//                 continue;
//             }
//             std::cout << sz << " " << entry.path().string()<< "\n" ;
//         }
//     }
// }