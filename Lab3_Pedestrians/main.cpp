#include "Types.h"
#include "PedestrianDetector.h"
#include "AnnotationParser.h"
#include <iostream>
#include <string>
#include <vector>
#include <filesystem>
#include <iomanip>
#include <opencv2/opencv.hpp>

// Специфичные инклуды для Windows-окна выбора файла
#include <windows.h>
#include <commdlg.h>

namespace fs = std::filesystem;

// Функция для вызова стандартного проводника Windows
std::string openFileDialog() {
    char filename[MAX_PATH] = "";
    OPENFILENAMEA ofn;
    ZeroMemory(&ofn, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = NULL;
    ofn.lpstrFilter = "Images (*.png;*.jpg;*.jpeg)\0*.png;*.jpg;*.jpeg\0All Files (*.*)\0*.*\0";
    ofn.lpstrFile = filename;
    ofn.nMaxFile = MAX_PATH;
    ofn.Flags = OFN_EXPLORER | OFN_FILEMUSTEXIST | OFN_HIDEREADONLY;
    ofn.lpstrTitle = "Выберите изображение для распознавания пешеходов";

    if (GetOpenFileNameA(&ofn)) {
        return std::string(filename);
    }
    return "";
}

std::string getArg(int argc, char* argv[], const std::string& name) {
    for (int i = 1; i < argc - 1; ++i) {
        if (std::string(argv[i]) == name) return argv[i + 1];
    }
    return "";
}

void runDetect(int argc, char* argv[]) {
    std::string imagePath = getArg(argc, argv, "--image");
    std::string modelPath = getArg(argc, argv, "--model");
    if (modelPath.empty()) modelPath = "Model/pedestrian_svm.bin";
    std::string outputPath = getArg(argc, argv, "--out");
    if (outputPath.empty()) outputPath = "result.png";

    std::string thresholdStr = getArg(argc, argv, "--threshold");
    double threshold = thresholdStr.empty() ? 0.0 : std::stod(thresholdStr);

    std::string stepStr = getArg(argc, argv, "--step");
    int step = stepStr.empty() ? 8 : std::stoi(stepStr);

    if (imagePath.empty() || !fs::exists(imagePath)) {
        std::cout << "Укажите картинку: --detect --image path.png\n";
        return;
    }

    cv::Mat bitmap = cv::imread(imagePath);
    PedestrianDetector detector(modelPath);
    auto detections = detector.detect(bitmap, step, threshold);

    cv::Mat result = PedestrianDetector::drawResult(bitmap, detections);
    cv::imwrite(outputPath, result);

    std::cout << "Найдено рамок: " << detections.size() << ". Результат сохранён: " << outputPath << "\n";
}

void runEvaluate(int argc, char* argv[]) {
    std::string imagesDir = getArg(argc, argv, "--images");
    std::string annotationsPath = getArg(argc, argv, "--annotations");
    std::string modelPath = getArg(argc, argv, "--model");
    if (modelPath.empty()) modelPath = "Model/pedestrian_svm.bin";

    std::string thresholdStr = getArg(argc, argv, "--threshold");
    double threshold = thresholdStr.empty() ? 0.0 : std::stod(thresholdStr);

    std::string stepStr = getArg(argc, argv, "--step");
    int step = stepStr.empty() ? 8 : std::stoi(stepStr);

    if (imagesDir.empty() || annotationsPath.empty()) {
        std::cout << "Укажите: --evaluate --images folder --annotations file.idl\n";
        return;
    }

    auto annotations = AnnotationParser::parse(annotationsPath);
    PedestrianDetector detector(modelPath);

    int totalGt = 0, totalDet = 0, totalTp = 0;

    for (const auto& [name, gtBoxes] : annotations) {
        fs::path path = fs::path(imagesDir) / (name + ".png");
        if (!fs::exists(path)) path = fs::path(imagesDir) / name;
        if (!fs::exists(path)) continue;

        cv::Mat bitmap = cv::imread(path.string());
        auto detections = detector.detect(bitmap, step, threshold);
        auto m = PedestrianDetector::calculateMetrics(gtBoxes, detections);

        totalGt += m.groundTruth;
        totalDet += m.detected;
        totalTp += m.truePositive;

        std::cout << "[" << name << "] GT:" << m.groundTruth << " Det:" << m.detected
            << " TP:" << m.truePositive << " FP:" << m.falsePositive << " FN:" << m.falseNegative
            << " P:" << std::fixed << std::setprecision(1) << (m.precision() * 100.0) << "%"
            << " R:" << (m.recall() * 100.0) << "%"
            << " F1:" << (m.f1() * 100.0) << "%\n";
    }

    int fp = totalDet - totalTp;
    int fn = totalGt - totalTp;
    double p = totalDet > 0 ? (double)totalTp / totalDet : 0;
    double r = totalGt > 0 ? (double)totalTp / totalGt : 0;
    double f1 = p + r > 0 ? 2.0 * p * r / (p + r) : 0;

    std::cout << "=== РЕЗУЛЬТАТЫ ОЦЕНКИ ===\n";
    std::cout << "GT:" << totalGt << " Det:" << totalDet << " TP:" << totalTp << " FP:" << fp << " FN:" << fn << "\n";
    std::cout << "Precision:" << std::setprecision(2) << (p * 100.0) << "% "
        << "Recall:" << (r * 100.0) << "% "
        << "F1:" << (f1 * 100.0) << "%\n";
}

int main(int argc, char* argv[]) {
    // Включаем поддержку UTF-8 в консоли Windows для корректного вывода кириллицы
    setlocale(LC_ALL, "Russian");

    if (argc > 1 && std::string(argv[1]) == "--detect") {
        runDetect(argc, argv);
        return 0;
    }
    if (argc > 1 && std::string(argv[1]) == "--evaluate") {
        runEvaluate(argc, argv);
        return 0;
    }

    // РЕЖИМ ПО УМОЛЧАНИЮ (БЕЗ ФЛАГОВ)
    std::cout << "Открытие проводника для выбора изображения...\n";
    std::string imagePath = openFileDialog();

    if (imagePath.empty()) {
        std::cout << "Файл не был выбран. Завершение работы.\n";
        return 0;
    }

    // Загрузка выбранной картинки
    cv::Mat bitmap = cv::imread(imagePath);
    if (bitmap.empty()) {
        std::cout << "Ошибка: Не удалось загрузить выбранное изображение!\n";
        system("pause");
        return 0;
    }

    // Автоматический поиск весов модели на один и два уровня выше 
    std::string modelPath = "pedestrian_svm.bin";
    if (!fs::exists(modelPath)) modelPath = "Model/pedestrian_svm.bin";
    if (!fs::exists(modelPath)) modelPath = "../Model/pedestrian_svm.bin";
    if (!fs::exists(modelPath)) modelPath = "../../Model/pedestrian_svm.bin";
    if (!fs::exists(modelPath)) modelPath = "../pedestrian_svm.bin";
    if (!fs::exists(modelPath)) modelPath = "../../pedestrian_svm.bin";

    if (!fs::exists(modelPath)) {
        std::cout << "Ошибка: Файл модели 'pedestrian_svm.bin' не найден!\n";
        std::cout << "Текущая директория программы: " << fs::current_path() << "\n";
        system("pause");
        return 0;
    }

    if (!fs::exists(modelPath)) {
        std::cout << "Ошибка: Файл модели 'pedestrian_svm.bin' не найден в корне или папке Model!\n";
        system("pause");
        return 0;
    }

    try {
        PedestrianDetector detector(modelPath);
        std::cout << "Идет сканирование кадра скользящим окном (пожалуйста, подождите)...\n";

        // Порог 0.0 и шаг окна 8
        auto detections = detector.detect(bitmap, 8, 0.8);
        cv::Mat result = PedestrianDetector::drawResult(bitmap, detections);

        std::cout << "Распознавание завершено. Найдено объектов: " << detections.size() << "\n";
        std::cout << "Окно закроется при нажатии любой клавиши на клавиатуре...\n";

        // Отображение графического окна OpenCV с результатом
        cv::namedWindow("Результирующий кадр (C++)", cv::WINDOW_AUTOSIZE);
        cv::imshow("Результирующий кадр (C++)", result);

        cv::waitKey(0); // Ожидание клика клавиши внутри окна картинки
        cv::destroyAllWindows();
    }
    catch (const std::exception& e) {
        std::cout << "Произошло исключение во время обработки: " << e.what() << "\n";
        system("pause");
    }

    return 0;
}