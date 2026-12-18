#define NOMINMAX
#include <FL/Fl.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Double_Window.H>
#include <FL/Fl_Native_File_Chooser.H>
#include <FL/fl_draw.H>
#include <functional>
#include <future>
#include <random>

#include "art.h"
#include "desktop.h"

using Clock = chrono::steady_clock;
Fl_Color rgb(unsigned c) { return fl_rgb_color(c >> 16, c >> 8, c); }
const auto base = rgb(0x10141e), panel = rgb(0x1a2030), button = rgb(0x2a3347),
           ink = rgb(0xf1f5ff), soft = rgb(0xafbed6), mint = rgb(0x76ecc6);
struct Canvas : Fl_Box {
  shared_ptr<Frame> image;
  double phase = 0;
  int effect = 0;
  Canvas(int x, int y, int w, int h) : Fl_Box(x, y, w, h) {}
  void draw() override {
    if (!image)
      return;
    fl_push_clip(x(), y(), w(), h());
    fl_draw_image((uchar *)image->pixels.data(), x(), y(), image->w, image->h,
                  3);
    if (effect)
      for (int i = 1; i <= 125; i++) {
        double z = noise(i + 500), speed = .022 + .06 * z;
        double u = noise(i) + .013 * sin(phase + i),
               v = fmod(noise(i + 200) + phase * speed * (effect == 2 ? 3 : 1),
                        1.);
        if (effect == 3)
          v = 1 - v;
        int px = x() + int(u * w()), py = y() + int(v * h());
        auto col =
            image->at(clamp(px - x(), 0, w() - 1), clamp(py - y(), 0, h() - 1));
        auto light =
            mix(col, effect == 3 ? Color{255, 201, 93} : Color{230, 250, 255},
                .45 + .35 * sin(i + phase));
        fl_color(fl_rgb_color(light.r, light.g, light.b));
        int r = 1 + int(z * h() / 430);
        if (effect == 2)
          fl_line(px, py, px - r * 2, py + r * 6);
        else
          fl_pie(px, py, r + 1, r + 1, 0, 360);
      }
    fl_pop_clip();
  }
};
struct Action : Fl_Button {
  function<void()> fn;
  shared_ptr<Frame> thumb;
  bool selected = false;
  Action(int x, int y, int w, int h, const char *title, function<void()> f)
      : Fl_Button(x, y, w, h, title), fn(f) {
    box(FL_FLAT_BOX);
    color(button);
    labelcolor(ink);
    labelsize(14);
    labelfont(FL_HELVETICA_BOLD);
  }
  void draw() override {
    if (!thumb) {
      Fl_Button::draw();
      return;
    }
    fl_draw_image((uchar *)thumb->pixels.data(), x(), y(), w(), h() - 30, 3);
    fl_color(selected ? mint : button);
    fl_rectf(x(), y() + h() - 30, w(), 30);
    fl_color(selected ? base : ink);
    fl_font(FL_HELVETICA_BOLD, 14);
    fl_draw(label(), x(), y() + h() - 30, w(), 30, FL_ALIGN_CENTER);
    if (selected || Fl::focus() == this) {
      fl_color(mint);
      fl_rect(x(), y(), w(), h());
    }
  }
  void activeColor(bool on) {
    color(on ? mint : button);
    labelcolor(on ? base : ink);
    redraw();
  }
};
Fl_Box *textBox(int x, int y, int w, int h, const char *title, int size = 14,
                Fl_Color c = soft) {
  auto a = new Fl_Box(x, y, w, h, title);
  a->align(FL_ALIGN_INSIDE | FL_ALIGN_LEFT | FL_ALIGN_CLIP);
  a->labelcolor(c);
  a->labelsize(size);
  a->labelfont(FL_HELVETICA_BOLD);
  return a;
}
struct App {
  Fl_Double_Window win{888, 578, "Drift  /  Project Uno"};
  Canvas *preview;
  Fl_Box *status, *title;
  Action *simple, *advanced, *effect, *interval, *order, *liveButton, *fit,
      *dim, *speed, *next, *add, *still;
  vector<Action *> tiles;
  vector<Fl_Widget *> detail, hints;
  unique_ptr<Fl_Double_Window> live;
  Canvas *background = nullptr;
  vector<string> files;
  shared_ptr<Frame> source;
  int index = 0, fx = 1, intervalId = 0, brightness = 100, rate = 1;
  bool randomize = false, contain = false;
  mt19937 rng{unsigned(time(nullptr))};
  future<void> job;
  Clock::time_point due, last = Clock::now();
  int periods[5] = {0, 60, 300, 900, 3600};
  void say(const char *s, bool error = false) {
    status->copy_label(s);
    status->labelcolor(error ? rgb(0xffa592) : soft);
  }
  template <typename F> void protect(F f) {
    try {
      f();
    } catch (const exception &e) {
      say(e.what(), true);
    } catch (...) {
      say("Action failed. Try another scene.", true);
    }
  }
  Action *action(int x, int y, int w, int h, const char *label,
                 function<void()> f) {
    auto a = new Action(x, y, w, h, label, f);
    a->callback(
        [](Fl_Widget *widget, void *p) {
          auto app = static_cast<App *>(p);
          app->protect([&] { static_cast<Action *>(widget)->fn(); });
        },
        this);
    return a;
  }
  void mode(bool full) {
    simple->activeColor(!full);
    advanced->activeColor(full);
    for (auto d : hints)
      if (full)
        d->hide();
      else
        d->show();
    for (auto d : detail)
      if (full)
        d->show();
      else
        d->hide();
    win.redraw();
  }
  void schedule() { due = Clock::now() + chrono::seconds(periods[intervalId]); }
  void labels() {
    const char *effects[] = {"None", "Snow", "Rain", "Fireflies"};
    const char *times[] = {"Off", "1 min", "5 min", "15 min", "1 hour"};
    effect->copy_label((string("Motion   /   ") + effects[fx]).c_str());
    interval->copy_label((string("Rotate   /   ") + times[intervalId]).c_str());
    order->label(randomize ? "Shuffle" : "In order");
    fit->label(contain ? "Photo fit   /   Contain" : "Photo fit   /   Cover");
    dim->copy_label(("Light   " + to_string(brightness) + "%").c_str());
    speed->copy_label(("Speed   " + to_string(rate) + "x").c_str());
    liveButton->label(live ? "Stop live" : "Start live");
    for (int i = 0; i < 3; i++) {
      tiles[i]->selected = i == index;
      tiles[i]->redraw();
    }
    if (index < 3)
      title->label(tiles[index]->label());
    else
      title->copy_label(
          ("Photo " + to_string(index - 2) + " of " + to_string(files.size()))
              .c_str());
    win.redraw();
  }
  shared_ptr<Frame> make(int i, int w, int h, const shared_ptr<Frame> &src) {
    auto result = make_shared<Frame>(i < 3 ? landscape(i, w, h)
                                           : scalePhoto(*src, w, h, contain));
    if (brightness < 100)
      for (auto &c : result->pixels)
        c = mix({0, 0, 0}, c, brightness * .01f);
    return result;
  }
  void selectScene(int i) {
    if (i < 0)
      throw runtime_error("Invalid scene.");
    auto img = i < 3
                   ? nullptr
                   : (i == index ? source
                                 : make_shared<Frame>(photo(files.at(i - 3))));
    auto small = make(i, preview->w(), preview->h(), img);
    if (background)
      background->image = make(i, background->w(), background->h(), img);
    index = i;
    source = img;
    preview->image = small;
    labels();
    schedule();
    if (background)
      background->redraw();
  }
  void advance() {
    const int count = files.empty() ? 3 : int(files.size());
    const int offset = files.empty() ? 0 : 3;
    if (count == 1) {
      say("Only one photo in this playlist.");
      return;
    }
    // Visit each alternative at most once. The current frame is cached,
    // so selecting it would falsely count as a successful file read.
    vector<int> candidates;
    for (int step = 1; step < count; ++step)
      candidates.push_back(offset + (index - offset + step) % count);
    if (randomize)
      shuffle(candidates.begin(), candidates.end(), rng);
    for (int candidate : candidates) {
      try {
        selectScene(candidate);
        say(candidate == candidates.front() ? "Scene changed."
                                            : "Skipped unreadable photos.");
        return;
      } catch (const runtime_error &) {
        if (files.empty())
          throw;
      }
    }
    intervalId = 0;
    labels();
    say("No other readable photos. Rotation stopped. Check files and try Next.",
        true);
  }
  void browse() {
    Fl_Native_File_Chooser dialog;
    dialog.title("Choose one or more photos");
    dialog.type(Fl_Native_File_Chooser::BROWSE_MULTI_FILE);
    dialog.filter("Photos\t*.{jpg,jpeg,png,bmp,JPG,JPEG,PNG,BMP}");
    int result = dialog.show();
    if (result == 1)
      return;
    if (result < 0 || !dialog.count())
      throw runtime_error("Could not open the photo picker.");
    if (dialog.count() > 100)
      throw runtime_error("Choose up to 100 photos at a time.");
    vector<string> list;
    for (int i = 0; i < dialog.count(); i++)
      list.emplace_back(dialog.filename(i));
    loadList(move(list));
  }
  void loadList(vector<string> list) {
    if (list.empty() || list.size() > 100)
      throw runtime_error("Choose between 1 and 100 photos.");
    int old = index;
    files.swap(list);
    index = -1; // New paths can reuse the previous playlist's indices.
    try {
      for (size_t i = 0; i < files.size(); ++i) {
        try {
          selectScene(3 + int(i));
          say(i ? "Photo playlist loaded. Skipped unreadable photos."
                : "Photo playlist loaded. Next cycles your photos.");
          return;
        } catch (const runtime_error &) {
          if (i + 1 == files.size())
            throw;
        }
      }
    } catch (...) {
      files.swap(list);
      index = old;
      throw;
    }
  }
  void stop() {
    background = nullptr;
    live.reset();
    labels();
    say("Live wallpaper stopped.");
  }
  void start() {
    if (live) {
      stop();
      return;
    }
    int w, h;
    int x, y;
    Fl::screen_xywh(x, y, w, h, 0);
    auto img = make(index, w, h, source);
    Fl_Group::current(nullptr);
    auto layer = make_unique<Fl_Double_Window>(x, y, w, h, "Drift Live");
    layer->border(0);
    auto view = new Canvas(0, 0, w, h);
    view->image = img;
    view->effect = fx;
    layer->end();
    layer->callback([](Fl_Widget *w) { w->hide(); });
    if (!attach(*layer))
      throw runtime_error("Live layer unavailable here. Try Set still.");
    live = move(layer);
    background = view;
    labels();
    say("Live layer started. Keep Drift open. If hidden, try Set still.");
  }
  void apply(void (*save)(const Frame &) = saveStill) {
    if (job.valid())
      return;
    int x, y, w, h;
    Fl::screen_xywh(x, y, w, h, 0);
    auto img = make(index, w, h, source);
    job = async(launch::async, [img, save] { save(*img); });
    still->deactivate();
    liveButton->deactivate();
    say("Applying a snapshot...");
  }
  void tick() {
    if (job.valid() &&
        job.wait_for(chrono::seconds(0)) == future_status::ready) {
      still->activate();
      liveButton->activate();
      protect([&] {
        // Keep the existing live layer until the desktop accepts the still.
        job.get();
        if (live)
          stop();
        say("Still wallpaper applied. You can close Drift.");
      });
    }
    if (live && !live->shown())
      stop();
    auto now = Clock::now();
    if (intervalId && now >= due) {
      schedule();
      protect([&] { advance(); });
    }
    preview->phase +=
        min(.25, chrono::duration<double>(now - last).count()) * rate;
    last = now;
    if (fx) {
      if (win.visible())
        preview->redraw();
      if (background) {
        background->phase = preview->phase;
        background->redraw();
      }
    }
  }
  static void timer(void *p) {
    auto app = static_cast<App *>(p);
    app->protect([&] { app->tick(); });
    Fl::add_timeout(app->fx ? .066 : .3, timer, p);
  }
  App() {
    win.color(base);
    auto card = new Fl_Box(568, 80, 296, 422);
    card->box(FL_FLAT_BOX);
    card->color(panel);
    textBox(24, 15, 101, 47, "Drift", 34, mint);
    textBox(126, 22, 300, 36, "WALLPAPER STUDIO", 12);
    simple = action(584, 22, 128, 38, "Simple", [this] { mode(false); });
    advanced = action(716, 22, 132, 38, "Advanced", [this] { mode(true); });
    preview = new Canvas(24, 80, 528, 297);
    title = textBox(24, 383, 292, 44, "", 20, ink);
    add = action(320, 388, 140, 34, "+  Photos", [this] { browse(); });
    next = action(468, 388, 84, 34, "Next  >", [this] { advance(); });
    const char *names[] = {"Amber Lake", "Polar Tide", "Lilac Hills"};
    for (int i = 0; i < 3; i++) {
      auto a = action(24 + i * 180, 434, 168, 112, names[i], [this, i] {
        selectScene(i);
        files.clear();
        say("Built-in playlist selected.");
      });
      a->thumb = make_shared<Frame>(landscape(i, 168, 82));
      tiles.push_back(a);
    }
    textBox(588, 94, 244, 28, "PLAYBACK", 12, mint);
    effect = action(588, 132, 256, 42, "", [this] {
      fx = (fx + 1) % 4;
      preview->effect = fx;
      if (background) {
        background->effect = fx;
        background->redraw();
      }
      labels();
    });
    interval = action(588, 184, 150, 42, "", [this] {
      intervalId = (intervalId + 1) % 5;
      schedule();
      labels();
      say("Rotation affects preview and live mode only.");
    });
    order = action(746, 184, 98, 42, "", [this] {
      randomize = !randomize;
      labels();
    });
    hints.push_back(textBox(588, 254, 255, 24, "QUICK GUIDE", 12, mint));
    hints.push_back(
        textBox(588, 286, 255, 22, "Set still saves one frame.", 14, ink));
    hints.push_back(
        textBox(588, 312, 255, 22, "For motion and rotation, start", 14, soft));
    hints.push_back(
        textBox(588, 334, 255, 22, "live and keep Drift running.", 14, soft));
    detail.push_back(textBox(588, 242, 248, 25, "APPEARANCE", 12, mint));
    fit = action(588, 275, 256, 40, "", [this] {
      contain = !contain;
      selectScene(index);
    });
    dim = action(588, 324, 124, 40, "", [this] {
      brightness = brightness == 40 ? 100 : brightness - 15;
      selectScene(index);
    });
    speed = action(720, 324, 124, 40, "", [this] {
      rate = rate % 3 + 1;
      labels();
    });
    detail.insert(detail.end(), {fit, dim, speed});
    textBox(588, 389, 254, 25, "DESKTOP", 12, mint);
    still = action(588, 426, 117, 50, "Set still", [this] { apply(); });
    liveButton = action(713, 426, 131, 50, "Start live", [this] { start(); });
    liveButton->activeColor(true);
    status = textBox(24, 549, 850, 25,
                     "Choose a scene or add photos. Click settings to cycle "
                     "through options.",
                     13);
    win.end();
    win.callback(
        [](Fl_Widget *, void *p) {
          auto a = static_cast<App *>(p);
          a->stop();
          a->win.hide();
        },
        this);
    preview->effect = fx;
    selectScene(0);
    mode(false);
  }
  ~App() { Fl::remove_timeout(timer, this); }
};
#ifndef TESTING
int main() {
  try {
    Fl::scheme("gtk+");
    Fl::background(34, 41, 59);
    Fl::foreground(240, 245, 255);
    Fl::background2(26, 32, 48);
    App app;
    app.win.show();
    Fl::add_timeout(.06, App::timer, &app);
    return Fl::run();
  } catch (const exception &e) {
    fprintf(stderr, "%s\n", e.what());
    return 1;
  }
}
#endif
