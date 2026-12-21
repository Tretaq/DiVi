# DiVi

**DiVi** is a terminal disk ussage analyser for Linux, written in C++17. Brows a directory as a sorted list or switch to a colored treemap where everything is in ratio to the size it takes.

There are 3 vievs text interactive and treemap. 

![img.png](img.png)
![img_1.png](img_1.png)

## Features 
- **Two views:**: a list with percenteges and text bars, and a squarified treemap.
- Accurate sizes: reports disk ussage. same mesure as 'du -sh'
- Permission errors don't stop the scan 
- Keyboard navigation: drill into folders, go back, and more.
- Colors by type

## Build 

You need C++17 and Ncurses

```bash
git clone https://github.com/Tretaq/DiVi.git
cd DiVi
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```
## Usage 

```shell
./DiVi [-i] [-d N | --depth N] [-s size|name | --sort size|name] <path>]
```

| Option | Meaning |
|---|---|
| `-i`, `--interactive` | Open the interactive browser (list + treemap) |
| `-d N`, `--depth N` | Text mode only: how many levels to print (default 1) |
| `-s size\|name` | Sort by size (default) or name |

Examples: 

```bash
./build/DiVi -d 2 ~/projects
./build/DiVi -i /usr
```
## Keys (interactive mode)

| Key | Action |
|---|---|
| `Up` `Down` | Move the selection (list view) |
| `Up` `Down` `Left` `Right` | Move between blocks (treemap view) |
| `Enter` | Open the selected folder |
| `Backspace` | Go up one level |
| `Tab` | Switch between list and treemap |
| `PgUp` `PgDn` `Home` `End` | Jump through the list |
| `q` | Quit |

## TO DO 
- Tbh? there's no much to do more maybe fix some things here and there but not anything more.

 i'm losing my sanity with every week of terra :<