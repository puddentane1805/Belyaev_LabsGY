#include <SFML/Graphics.hpp>
#include <algorithm>
#include <filesystem>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>
#include <windows.h>
#include "PathfinderProcessor.h"

// ----------------------------------------------------------------
// RgbImage <-> sf::Image  (SFML 3.x API)
// ----------------------------------------------------------------
static sf::Image rgbToSfImage(const RgbImage& img)
{
    std::vector<std::uint8_t> pixels(img.w * img.h * 4);
    for (int y = 0; y < img.h; ++y)
    for (int x = 0; x < img.w; ++x) {
        int i = (y * img.w + x) * 4;
        pixels[i+0] = img.get(y,x,0);
        pixels[i+1] = img.get(y,x,1);
        pixels[i+2] = img.get(y,x,2);
        pixels[i+3] = 255;
    }
    sf::Image si({(unsigned)img.w, (unsigned)img.h}, pixels.data());
    return si;
}

static RgbImage sfImageToRgb(const sf::Image& si)
{
    RgbImage out((int)si.getSize().y, (int)si.getSize().x);
    const std::uint8_t* px = si.getPixelsPtr();
    for (int y = 0; y < out.h; ++y)
    for (int x = 0; x < out.w; ++x) {
        int i = (y * out.w + x) * 4;
        out.get(y,x,0) = px[i+0];
        out.get(y,x,1) = px[i+1];
        out.get(y,x,2) = px[i+2];
    }
    return out;
}

// ----------------------------------------------------------------
// Windows file dialogs
// ----------------------------------------------------------------
static std::string openFileDialog()
{
    char filename[MAX_PATH] = {};
    OPENFILENAMEA ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.lpstrFile   = filename;
    ofn.nMaxFile    = MAX_PATH;
    ofn.lpstrFilter = "Images\0*.bmp;*.png;*.jpg;*.jpeg\0All\0*.*\0";
    ofn.Flags       = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR;
    if (GetOpenFileNameA(&ofn)) return filename;
    return {};
}
static std::string saveFileDialog()
{
    char filename[MAX_PATH] = "pathfinder_result.png";
    OPENFILENAMEA ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.lpstrFile   = filename;
    ofn.nMaxFile    = MAX_PATH;
    ofn.lpstrFilter = "PNG\0*.png\0JPEG\0*.jpg\0";
    ofn.lpstrDefExt = "png";
    ofn.Flags       = OFN_OVERWRITEPROMPT | OFN_NOCHANGEDIR;
    if (GetSaveFileNameA(&ofn)) return filename;
    return {};
}

// ----------------------------------------------------------------
// Button  (SFML 3.x: setPosition({x,y}), Text needs font in ctor)
// ----------------------------------------------------------------
struct Button {
    sf::RectangleShape shape;
    sf::Text           label;
    bool               enabled = true;

    Button(const std::string& text, const sf::Font& font,
           float x, float y, float w, float h,
           sf::Color bg = sf::Color(70,130,180))
        : label(font, text, 15)
    {
        shape.setPosition({x, y});
        shape.setSize({w, h});
        shape.setFillColor(bg);
        shape.setOutlineColor(sf::Color(200,200,200));
        shape.setOutlineThickness(1);

        auto bounds = label.getLocalBounds();
        label.setOrigin({bounds.position.x + bounds.size.x/2.f,
                         bounds.position.y + bounds.size.y/2.f});
        label.setPosition({x + w/2.f, y + h/2.f});
    }

    bool contains(sf::Vector2i pos) const {
        return shape.getGlobalBounds().contains({(float)pos.x,(float)pos.y});
    }

    void draw(sf::RenderWindow& win) const {
        sf::RectangleShape s = shape;
        sf::Text t = label;
        if (!enabled) {
            s.setFillColor(sf::Color(100,100,100));
            t.setFillColor(sf::Color(160,160,160));
        }
        win.draw(s);
        win.draw(t);
    }
};

// ----------------------------------------------------------------
// App
// ----------------------------------------------------------------
struct App {
    sf::RenderWindow window;
    sf::Font         font;

    RgbImage  loadedImage;
    bool      hasLoaded = false;

    std::unique_ptr<ProcessingResult> result;
    int stepIndex = -1;

    sf::Texture displayTex;
    sf::Sprite  displaySprite{displayTex};   // SFML3: Sprite needs texture in ctor
    sf::Text    statusText{font, "", 14};

    std::vector<Button> buttons; // 0=Load 1=Process 2=Next 3=Save

    static constexpr int TOOLBAR_H = 55;
    static constexpr int WIN_W     = 1100;
    static constexpr int WIN_H     = 760;

    App() : window(sf::VideoMode({(unsigned)WIN_W,(unsigned)WIN_H}),
                   "Pathfinder - poisk klada",
                   sf::Style::Default)
    {
        window.setFramerateLimit(60);

        // Load font
        for (auto& p : {
            "C:/Windows/Fonts/arial.ttf",
            "C:/Windows/Fonts/segoeui.ttf",
            "C:/Windows/Fonts/tahoma.ttf"
        }) {
            if (font.openFromFile(p)) break;
        }

        buildButtons();
        statusText.setFillColor(sf::Color::White);
        statusText.setPosition({8.f, (float)(WIN_H - 26)});
    }

    void buildButtons()
    {
        buttons.clear();
        float bh=35, by=10, x=10;
        buttons.emplace_back("Zagruzit",    font, x, by, 120, bh); x+=128;
        buttons.emplace_back("Najti klad!", font, x, by, 120, bh, sf::Color(39,174,96)); x+=128;
        buttons.emplace_back("Dalee >>",    font, x, by, 110, bh, sf::Color(200,120,0)); x+=118;
        buttons.emplace_back("Sohranit",    font, x, by, 120, bh);
    }

    void updateButtons()
    {
        buttons[1].enabled = hasLoaded;
        buttons[2].enabled = result && stepIndex < (int)result->steps.size();
        buttons[3].enabled = result && result->hasResult;
    }

    void setDisplay(const RgbImage& img)
    {
        auto si = rgbToSfImage(img);
        if (!displayTex.loadFromImage(si)) return;
        displayTex.setSmooth(true);
        displaySprite.setTexture(displayTex, true);

        float cw = (float)window.getSize().x;
        float ch = (float)window.getSize().y - TOOLBAR_H - 30;
        float sx = cw / img.w, sy = ch / img.h;
        float sc = std::min(sx, sy);
        displaySprite.setScale({sc, sc});
        float ox = (cw - img.w * sc) / 2.f;
        displaySprite.setPosition({ox, (float)TOOLBAR_H});
    }

    void showStatus(const std::string& s)
    {
        statusText.setString(s);
        statusText.setPosition({8.f, (float)window.getSize().y - 26});
    }

    void onLoad() {
        std::string path = openFileDialog();
        if (path.empty()) return;
        sf::Image si;
        if (!si.loadFromFile(path)) { showStatus("Oshibka zagruzki."); return; }
        loadedImage = sfImageToRgb(si);
        hasLoaded = true;
        result.reset();
        stepIndex = -1;
        setDisplay(loadedImage);
        showStatus("Izobrazhenie zagruzheno: " +
                   std::filesystem::path(path).filename().string());
        updateButtons();
    }

    void onProcess() {
        if (!hasLoaded) return;
        showStatus("Obrabotka...");
        window.clear(sf::Color(44,62,80));
        draw(); window.display();
        try {
            result = std::make_unique<ProcessingResult>(processImage(loadedImage));
            stepIndex = -1;
            updateButtons();
            onNext();
        } catch (const std::exception& e) {
            showStatus(std::string("Oshibka: ") + e.what());
        }
    }

    void onNext() {
        if (!result) return;
        ++stepIndex;
        if (stepIndex < (int)result->steps.size()) {
            setDisplay(result->steps[stepIndex].image);
            showStatus(result->steps[stepIndex].text);
        } else {
            if (result->hasResult) setDisplay(result->resultImage);
            showStatus(result->status);
        }
        updateButtons();
    }

    void onSave() {
        if (!result || !result->hasResult) return;
        std::string path = saveFileDialog();
        if (path.empty()) return;
        auto si = rgbToSfImage(result->resultImage);
        if (!si.saveToFile(path)) showStatus("Oshibka sohraneniya.");
        else showStatus("Sohranjeno: " + path);
    }

    void draw() {
        sf::RectangleShape toolbar({(float)window.getSize().x,(float)TOOLBAR_H});
        toolbar.setFillColor(sf::Color(44,62,80));
        window.draw(toolbar);
        for (auto& b : buttons) b.draw(window);
        if (displayTex.getSize().x > 0) window.draw(displaySprite);
        sf::RectangleShape sb({(float)window.getSize().x, 30.f});
        sb.setPosition({0.f,(float)window.getSize().y-30});
        sb.setFillColor(sf::Color(30,39,46));
        window.draw(sb);
        window.draw(statusText);
    }

    void run() {
        showStatus("Zagruzite izobrazhenie...");
        updateButtons();
        while (window.isOpen()) {
            while (auto ev = window.pollEvent()) {
                if (ev->is<sf::Event::Closed>()) window.close();

                if (const auto* r = ev->getIf<sf::Event::Resized>()) {
                    sf::FloatRect view({0,0},{(float)r->size.x,(float)r->size.y});
                    window.setView(sf::View(view));
                    buildButtons(); updateButtons();
                    statusText.setPosition({8.f,(float)r->size.y-26});
                }

                if (const auto* mb = ev->getIf<sf::Event::MouseButtonPressed>()) {
                    if (mb->button == sf::Mouse::Button::Left) {
                        auto pos = sf::Mouse::getPosition(window);
                        if (buttons[0].enabled && buttons[0].contains(pos)) onLoad();
                        if (buttons[1].enabled && buttons[1].contains(pos)) onProcess();
                        if (buttons[2].enabled && buttons[2].contains(pos)) onNext();
                        if (buttons[3].enabled && buttons[3].contains(pos)) onSave();
                    }
                }
            }
            window.clear(sf::Color(52,73,94));
            draw();
            window.display();
        }
    }
};

int main()
{
    App app;
    app.run();
    return 0;
}
