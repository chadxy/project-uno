#pragma once
#include <FL/Fl_Window.H>
#include <FL/x.H>
#include <filesystem>
#include <fstream>
#ifdef _WIN32
#include <shlobj.h>
#else
#include <X11/extensions/shape.h>
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

namespace fs = std::filesystem;
void bitmap(const Frame &img, const fs::path &path) {
  ofstream f;
  f.exceptions(ios::badbit | ios::failbit);
  f.open(path, ios::binary);
  auto le = [&](unsigned n, int bytes = 4) {
    while (bytes--) {
      f.put(char(n));
      n >>= 8;
    }
  };
  unsigned stride = (img.w * 3 + 3) & ~3;
  f << "BM";
  le(54 + stride * img.h);
  le(0);
  le(54);
  le(40);
  le(img.w);
  le(img.h);
  le(1, 2);
  le(24, 2);
  le(0);
  le(stride * img.h);
  for (int i = 0; i < 4; i++)
    le(0);
  vector<char> row(stride);
  for (int y = img.h - 1; y >= 0; y--) {
    for (int x = 0; x < img.w; x++) {
      auto c = img.pixels[y * img.w + x];
      row[3 * x] = c.b;
      row[3 * x + 1] = c.g;
      row[3 * x + 2] = c.r;
    }
    f.write(row.data(), stride);
  }
  f.close();
}
#ifdef _WIN32
fs::path folder() {
  wchar_t buf[MAX_PATH];
  if (FAILED(SHGetFolderPathW(nullptr, CSIDL_LOCAL_APPDATA, nullptr, 0, buf)))
    throw runtime_error("Cannot find AppData.");
  return fs::path(buf) / L"Drift";
}
void installStill(const fs::path &p) {
  if (!SystemParametersInfoW(SPI_SETDESKWALLPAPER, 0, (void *)p.c_str(),
                             SPIF_UPDATEINIFILE | SPIF_SENDCHANGE))
    throw runtime_error("Windows declined the wallpaper change.");
}
BOOL CALLBACK findLayer(HWND window, LPARAM result) {
  if (FindWindowExW(window, nullptr, L"SHELLDLL_DefView", nullptr)) {
    HWND layer = FindWindowExW(nullptr, window, L"WorkerW", nullptr);
    if (layer) {
      *reinterpret_cast<HWND *>(result) = layer;
      return FALSE;
    }
  }
  return TRUE;
}
bool attach(Fl_Window &win) {
  HWND shell = FindWindowW(L"Progman", nullptr), layer = nullptr;
  if (!shell)
    return false;
  DWORD_PTR ignored;
  SendMessageTimeoutW(shell, 0x052C, 0, 0, SMTO_ABORTIFHUNG, 800, &ignored);
  EnumWindows(findLayer, reinterpret_cast<LPARAM>(&layer));
  if (!layer)
    return false;
  win.show();
  HWND child = fl_xid(&win);
  SetWindowLongPtrW(child, GWL_STYLE, WS_CHILD | WS_VISIBLE);
  SetLastError(0);
  if (!SetParent(child, layer) && GetLastError())
    return false;
  return SetWindowPos(child, HWND_BOTTOM, 0, 0, win.w(), win.h(),
                      SWP_NOACTIVATE) != 0;
}
#else
fs::path folder() {
  auto home = getenv("HOME");
  if (!home || *home != '/')
    throw runtime_error("HOME is unavailable.");
  return fs::path(home) / ".local/share/drift";
}
bool run(vector<string> args) {
  vector<char *> argv = {(char *)"timeout", (char *)"5"};
  for (auto &arg : args)
    argv.push_back(arg.data());
  argv.push_back(nullptr);
  pid_t pid;
  if (posix_spawnp(&pid, "timeout", nullptr, nullptr, argv.data(), environ))
    return false;
  int status;
  while (waitpid(pid, &status, 0) < 0)
    if (errno != EINTR)
      return false;
  return WIFEXITED(status) && !WEXITSTATUS(status);
}
string uri(const string &path) {
  string r = "file://";
  const char *hex = "0123456789ABCDEF";
  for (unsigned char c : path) {
    if (isalnum(c) || strchr("/-_.~", c))
      r += c;
    else {
      r += '%';
      r += hex[c >> 4];
      r += hex[c & 15];
    }
  }
  return r;
}
void installStill(const fs::path &p) {
  string desktop =
      getenv("XDG_CURRENT_DESKTOP") ? getenv("XDG_CURRENT_DESKTOP") : "";
  for (char &c : desktop)
    c = tolower((unsigned char)c);
  auto has = [&](string name) { return desktop.find(name) != string::npos; };
  bool ok = false;
  if (has("xfce")) {
    auto closePipe = [](FILE *file) { pclose(file); };
    unique_ptr<FILE, decltype(closePipe)> props(
        popen("timeout 5 xfconf-query -c xfce4-desktop -l", "r"), closePipe);
    if (props) {
      char line[2048];
      while (fgets(line, sizeof line, props.get())) {
        string key(line, strcspn(line, "\r\n"));
        if (key.find("/backdrop/") == 0 && key.size() >= 11 &&
            key.substr(key.size() - 11) == "/last-image")
          ok = run({"xfconf-query", "-c", "xfce4-desktop", "-p", key, "-s",
                    p.string()}) ||
               ok;
      }
    }
  } else if (has("kde"))
    ok = run({"plasma-apply-wallpaperimage", p.string()});
  else if (has("gnome") || has("cinnamon") || has("unity") || has("mate")) {
    string schema = has("cinnamon") ? "org.cinnamon.desktop.background"
                    : has("mate")   ? "org.mate.background"
                                    : "org.gnome.desktop.background";
    ok = run({"gsettings", "set", schema,
              has("mate") ? "picture-filename" : "picture-uri",
              has("mate") ? p.string() : uri(p.string())});
    if (ok && has("gnome"))
      run({"gsettings", "set", schema, "picture-uri-dark", uri(p.string())});
  }
  if (!ok)
    throw runtime_error(
        "Desktop helper unavailable. See README for supported sessions.");
}
bool attach(Fl_Window &win) {
  if (getenv("WAYLAND_DISPLAY"))
    return false;
  int event, error;
  if (!XShapeQueryExtension(fl_display, &event, &error))
    return false;
  win.set_override();
  win.show();
  ::Window xid = fl_xid(&win);
  auto atom = [](const char *s) { return XInternAtom(fl_display, s, False); };
  Atom type = atom("_NET_WM_WINDOW_TYPE_DESKTOP");
  XChangeProperty(fl_display, xid, atom("_NET_WM_WINDOW_TYPE"), XA_ATOM, 32,
                  PropModeReplace, (unsigned char *)&type, 1);
  XShapeCombineRectangles(fl_display, xid, ShapeInput, 0, 0, nullptr, 0,
                          ShapeSet, Unsorted);
  XLowerWindow(fl_display, xid);
  XFlush(fl_display);
  return true;
}
#endif
void saveStill(const Frame &f) {
  auto dir = folder();
  fs::create_directories(dir);
  // Alternate names so a desktop that caches the last URI sees the change.
  auto file = dir / "scene-0.bmp", other = dir / "scene-1.bmp";
  if (fs::exists(file) &&
      (!fs::exists(other) ||
       fs::last_write_time(file) >= fs::last_write_time(other)))
    file = other;
  auto tmp = file;
  tmp += ".tmp";
  bitmap(f, tmp);
  fs::rename(tmp, file);
  installStill(file);
}
