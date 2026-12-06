#include "Window.h"

// dink-sim has its own main().
#define SDL_MAIN_HANDLED
#include <SDL.h>

#include <cstddef>
#include <cstdio>
#include <filesystem>
#include <memory>
#include <string>

#include "BoardRunner.h"
#include "Gallery.h"
#include "Png.h"
#include "WindowInput.h"

namespace dink::sim {

namespace {

constexpr Uint32 kLongPressMs = 500;
constexpr int kDarkestLevel = 15;
constexpr int kWhite = 255;
constexpr int kMaxDivisor = 4;
// What the title bar and the borders take from the height of the display.
constexpr int kFrameAllowance = 48;

const char* themeName(ui::Theme theme) { return theme == ui::Theme::Night ? "night" : "light"; }
const char* langName(ui::Lang lang) { return lang == ui::Lang::Vi ? "vi" : "en"; }

class Window {
 public:
  explicit Window(const WindowOptions& options) : at_(options) {}
  ~Window() {
    if (window_ != nullptr) SDL_DestroyWindow(window_);
  }

  bool open() {
    window_ = SDL_CreateWindow("dink-sim", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 1, 1, SDL_WINDOW_HIDDEN);
    if (window_ == nullptr) return false;
    if (!restart()) return false;
    SDL_ShowWindow(window_);
    present();
    return true;
  }

  // Returns false once the window is closed.
  bool handle(const SDL_Event& event) {
    switch (event.type) {
      case SDL_QUIT:
        return false;
      case SDL_WINDOWEVENT:
        if (event.window.event == SDL_WINDOWEVENT_EXPOSED) present();
        break;
      case SDL_KEYDOWN:
        if (event.key.repeat == 0) keyDown(event.key.keysym.sym);
        break;
      case SDL_KEYUP:
        keyUp(event.key.keysym.sym);
        break;
      case SDL_MOUSEBUTTONDOWN:
        if (event.button.button != SDL_BUTTON_LEFT) break;
        mouseDownAt_ = SDL_GetTicks();
        apply(mouseSnapshot(MouseEvent::Press, event.button.x, event.button.y, divisor_, false));
        break;
      case SDL_MOUSEMOTION:
        if ((event.motion.state & SDL_BUTTON_LMASK) == 0) break;
        apply(mouseSnapshot(MouseEvent::Move, event.motion.x, event.motion.y, divisor_, false));
        break;
      case SDL_MOUSEBUTTONUP:
        if (event.button.button != SDL_BUTTON_LEFT) break;
        apply(mouseSnapshot(MouseEvent::Release, event.button.x, event.button.y, divisor_,
                            SDL_GetTicks() - mouseDownAt_ >= kLongPressMs));
        break;
      default:
        break;
    }
    return true;
  }

 private:
  const boards::StateDef& state() const { return at_.board->states[at_.state]; }
  bool landscape() const { return at_.landscape && state().landscape; }

  // A new session on what is now asked for, in a window of its size.
  bool restart() {
    session_ = std::make_unique<Session>(state(), at_.theme, at_.lang, landscape());
    shown_ = session_->apply(fui::InputSnapshot{});
    if (shown_.image.levels.empty()) {
      std::fprintf(stderr, "dink-sim: cannot render %s/%s\n", at_.board->name, state().name);
      return false;
    }

    divisor_ = 1;
    SDL_Rect usable{};
    if (SDL_GetDisplayUsableBounds(0, &usable) == 0) {
      while (divisor_ < kMaxDivisor && (shown_.image.height / divisor_ > usable.h - kFrameAllowance ||
                                        shown_.image.width / divisor_ > usable.w)) {
        ++divisor_;
      }
    }
    const int width = shown_.image.width / divisor_;
    const int height = shown_.image.height / divisor_;
    int widthNow = 0;
    int heightNow = 0;
    SDL_GetWindowSize(window_, &widthNow, &heightNow);
    if (width != widthNow || height != heightNow) {
      SDL_SetWindowSize(window_, width, height);
      SDL_SetWindowPosition(window_, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
    }
    const std::string title = std::string("dink-sim: ") + at_.board->name + "/" + state().name + " " +
                              themeName(at_.theme) + " " + langName(at_.lang);
    SDL_SetWindowTitle(window_, title.c_str());
    return true;
  }

  void show() {
    if (restart()) present();
  }

  void apply(const fui::InputSnapshot& input) {
    shown_ = session_->apply(input);
    for (const RaisedAction& raised : shown_.actions) {
      std::printf("action: %s %d\n", actionName(raised.action), raised.value);
    }
    std::fflush(stdout);
    present();
  }

  // One window pixel is the mean of the logical pixels it stands for.
  void present() {
    const int width = shown_.image.width / divisor_;
    const int height = shown_.image.height / divisor_;
    SDL_Surface* screen = SDL_GetWindowSurface(window_);
    SDL_Surface* frame = SDL_CreateRGBSurfaceWithFormat(0, width, height, 32, SDL_PIXELFORMAT_ARGB8888);
    if (screen == nullptr || frame == nullptr) {
      if (frame != nullptr) SDL_FreeSurface(frame);
      return;
    }
    const int darkest = kDarkestLevel * divisor_ * divisor_;
    for (int y = 0; y < height; ++y) {
      Uint32* row =
          reinterpret_cast<Uint32*>(static_cast<Uint8*>(frame->pixels) + static_cast<size_t>(y) * frame->pitch);
      for (int x = 0; x < width; ++x) {
        int ink = 0;
        for (int dy = 0; dy < divisor_; ++dy) {
          const size_t line = static_cast<size_t>(y * divisor_ + dy) * shown_.image.width;
          for (int dx = 0; dx < divisor_; ++dx) ink += shown_.image.levels[line + x * divisor_ + dx];
        }
        const Uint8 gray = static_cast<Uint8>(kWhite - ink * kWhite / darkest);
        row[x] = SDL_MapRGB(frame->format, gray, gray, gray);
      }
    }
    SDL_BlitSurface(frame, nullptr, screen, nullptr);
    SDL_FreeSurface(frame);
    SDL_UpdateWindowSurface(window_);
  }

  static bool deviceKey(SDL_Keycode sym, SimKey* key) {
    switch (sym) {
      case SDLK_UP:
        *key = SimKey::Up;
        return true;
      case SDLK_PAGEUP:
        *key = SimKey::PageUp;
        return true;
      case SDLK_DOWN:
        *key = SimKey::Down;
        return true;
      case SDLK_PAGEDOWN:
        *key = SimKey::PageDown;
        return true;
      case SDLK_LEFT:
        *key = SimKey::Left;
        return true;
      case SDLK_RIGHT:
        *key = SimKey::Right;
        return true;
      case SDLK_RETURN:
      case SDLK_KP_ENTER:
        *key = SimKey::Enter;
        return true;
      case SDLK_SPACE:
        *key = SimKey::Space;
        return true;
      case SDLK_ESCAPE:
        *key = SimKey::Escape;
        return true;
      case SDLK_p:
        *key = SimKey::Power;
        return true;
      default:
        return false;
    }
  }

  void keyDown(SDL_Keycode sym) {
    SimKey key{};
    if (deviceKey(sym, &key)) {
      keyDown_ = sym;
      keyDownAt_ = SDL_GetTicks();
      return;
    }
    switch (sym) {
      case SDLK_LEFTBRACKET:
        at_.state = static_cast<uint16_t>((at_.state + at_.board->stateCount - 1) % at_.board->stateCount);
        show();
        break;
      case SDLK_RIGHTBRACKET:
        at_.state = static_cast<uint16_t>((at_.state + 1) % at_.board->stateCount);
        show();
        break;
      case SDLK_t:
        at_.theme = at_.theme == ui::Theme::Light ? ui::Theme::Night : ui::Theme::Light;
        show();
        break;
      case SDLK_l:
        at_.lang = at_.lang == ui::Lang::En ? ui::Lang::Vi : ui::Lang::En;
        show();
        break;
      case SDLK_s:
        save();
        break;
      default:
        break;
    }
  }

  // A device key acts when it is let go, as only then is a long press known.
  void keyUp(SDL_Keycode sym) {
    SimKey key{};
    if (!deviceKey(sym, &key) || sym != keyDown_) return;
    keyDown_ = SDLK_UNKNOWN;
    if (key == SimKey::Power) std::printf("key: power\n");
    apply(keySnapshot(key, SDL_GetTicks() - keyDownAt_ >= kLongPressMs));
  }

  void save() {
    const std::string folder = std::string(DINK_REPO_ROOT) + "/build/dink/boards";
    std::error_code error;
    std::filesystem::create_directories(folder, error);
    const std::string path =
        folder + "/window-" + at_.board->name + "-" + imageStem(state(), at_.theme, at_.lang, landscape()) + ".png";
    if (!error && writePng(path, shown_.image)) {
      std::printf("saved: %s\n", path.c_str());
    } else {
      std::printf("dink-sim: cannot write %s\n", path.c_str());
    }
    std::fflush(stdout);
  }

  WindowOptions at_;
  SDL_Window* window_ = nullptr;
  std::unique_ptr<Session> session_;
  RenderResult shown_;
  int divisor_ = 1;
  SDL_Keycode keyDown_ = SDLK_UNKNOWN;
  Uint32 keyDownAt_ = 0;
  Uint32 mouseDownAt_ = 0;
};

}  // namespace

int runWindow(const WindowOptions& options) {
  SDL_SetMainReady();
  // Device pixels: without this Windows stretches the window on a scaled display.
  SDL_SetHint("SDL_WINDOWS_DPI_AWARENESS", "permonitorv2");
  if (SDL_Init(SDL_INIT_VIDEO) != 0) {
    std::fprintf(stderr, "dink-sim: cannot open a window: %s\n", SDL_GetError());
    return 1;
  }
  int status = 0;
  {
    Window window(options);
    if (window.open()) {
      SDL_Event event;
      while (SDL_WaitEvent(&event) != 0) {
        // Only where the pointer is now is worth a frame.
        if (event.type == SDL_MOUSEMOTION) {
          SDL_Event later;
          while (SDL_PeepEvents(&later, 1, SDL_GETEVENT, SDL_MOUSEMOTION, SDL_MOUSEMOTION) > 0) event = later;
        }
        if (!window.handle(event)) break;
      }
    } else {
      std::fprintf(stderr, "dink-sim: cannot open a window: %s\n", SDL_GetError());
      status = 1;
    }
  }
  SDL_Quit();
  return status;
}

}  // namespace dink::sim
