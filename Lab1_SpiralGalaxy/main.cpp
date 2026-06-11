#include <SFML/Graphics.hpp>
#include "imgui.h"
#include "imgui-SFML.h"
#include "LenticularGalaxy.h"
#include "SpiralGalaxy.h"

const int ImageWidth = 800;
const int ImageHeight = 800;

enum GalaxyType { Lenticular, Spiral };

int main() {
    sf::RenderWindow window(sf::VideoMode({1180, 900}), "Galaxy Generator - C++");
    window.setFramerateLimit(60);

    if (!ImGui::SFML::Init(window)) {
        return -1;
    }

    ImGuiIO& io = ImGui::GetIO();
    io.Fonts->Clear();
    io.Fonts->AddFontFromFileTTF("C:/Windows/Fonts/arial.ttf", 16.0f);

    int currentType = GalaxyType::Lenticular;
    int radius = 400;
    int arms = 2;
    int tiltAngle = 0;

    float cColor[3] = { 1.0f, 1.0f, 1.0f };
    float eColor[3] = { 0.0f, 0.392f, 1.0f };

    sf::Texture galaxyTexture;
    (void)galaxyTexture.resize({ImageWidth, ImageHeight});

    sf::Sprite galaxySprite(galaxyTexture);
    bool triggerRender = true;
    sf::Clock deltaClock;

    while (window.isOpen()) {
        while (const std::optional<sf::Event> event = window.pollEvent()) {
            ImGui::SFML::ProcessEvent(window, *event);
            if (event->is<sf::Event::Closed>())
                window.close();
        }

        ImGui::SFML::Update(window, deltaClock.restart());

        ImGui::Begin("Galaxy Settings", nullptr, ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize);
        ImGui::SetWindowPos(ImVec2(820, 10), ImGuiCond_Always);
        ImGui::SetWindowSize(ImVec2(340, 840), ImGuiCond_Always);

        if (ImGui::RadioButton("Lenticular", &currentType, GalaxyType::Lenticular)) triggerRender = true;
        ImGui::SameLine();
        if (ImGui::RadioButton("Spiral", &currentType, GalaxyType::Spiral)) triggerRender = true;

        ImGui::Separator();

        if (ImGui::SliderInt("Radius", &radius, 50, 1000)) triggerRender = true;

        if (currentType == GalaxyType::Spiral) {
            if (ImGui::SliderInt("Spiral Arms", &arms, 1, 10)) triggerRender = true;
        } else {
            if (ImGui::SliderInt("Tilt Angle", &tiltAngle, 0, 360)) triggerRender = true;
        }

        if (ImGui::ColorEdit3("Center Color", cColor)) triggerRender = true;
        if (ImGui::ColorEdit3("Edge Color", eColor)) triggerRender = true;

        ImGui::Separator();

        if (ImGui::Button("Generate Image")) triggerRender = true;

        if (ImGui::Button("Save PNG")) {
            sf::Image screenshot = galaxyTexture.copyToImage();
            (void)screenshot.saveToFile("galaxy.png");
        }

        ImGui::End();

        if (triggerRender) {
            sf::Color centerSfColor(
                static_cast<uint8_t>(cColor[0] * 255),
                static_cast<uint8_t>(cColor[1] * 255),
                static_cast<uint8_t>(cColor[2] * 255));
            sf::Color edgeSfColor(
                static_cast<uint8_t>(eColor[0] * 255),
                static_cast<uint8_t>(eColor[1] * 255),
                static_cast<uint8_t>(eColor[2] * 255));

            sf::Image renderedImage;
            if (currentType == GalaxyType::Lenticular) {
                LenticularGalaxy lenticular(ImageWidth, ImageHeight, radius, radius / 2.0, 1.2, tiltAngle, centerSfColor, edgeSfColor);
                renderedImage = lenticular.render();
            } else {
                SpiralGalaxy spiral(ImageWidth, ImageHeight, arms, 300, 100, radius, centerSfColor, edgeSfColor);
                renderedImage = spiral.render();
            }

            (void)galaxyTexture.loadFromImage(renderedImage);
            galaxySprite.setTexture(galaxyTexture);
            triggerRender = false;
        }

        window.clear(sf::Color::Black);
        window.draw(galaxySprite);
        ImGui::SFML::Render(window);
        window.display();
    }

    ImGui::SFML::Shutdown();
    return 0;
}