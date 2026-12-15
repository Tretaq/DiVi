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




Node scan(const fs::path& path, SeenSet seen) {
    Node node;
    node.name = path.filename().string();
    struct stat st;
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: " << (argc > 0 ? argv[0] : "walk") << " <directory>\n";
        return 1;
    }
    fs::path start_path(argv[1]);
    std::error_code ec;
    if (!fs::exists(start_path,ec)) {
        std::cerr << "Error: path '" << start_path.string() << "' does not exist.\n";
        return 1;
    }
    // walk(start_path);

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