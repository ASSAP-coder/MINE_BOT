#include <iostream>
#include <Windows.h>
#include <vector>
#include <string>
#include <random>
#include <chrono>
#include <thread>
#include <conio.h>
#include <iomanip>
#include <atomic>
#include <mutex>
using namespace std;
// Глобальные флаги для корректной остановки
atomic<bool> g_running(false);
atomic<bool> g_stop_requested(false);
HANDLE g_main_thread = nullptr;

class MinecraftInputBot {
private:
    // Конфигурация
    double minHoldTime;
    double maxHoldTime;
    double minPauseTime;
    double maxPauseTime;
    bool autoShift;

    // Клавиши для нажатия
    vector<string> keys = { "W", "A", "S", "D" };

    // Генератор случайных чисел
    random_device rd;
    mt19937 gen;

    // Для управления мышкой (опционально)
    bool useMouse;
    double mouseClickInterval;
    chrono::steady_clock::time_point lastMouseClick;

    // Мьютекс для безопасного доступа
    mutex bot_mutex;

public:
    MinecraftInputBot() :
        minHoldTime(0.1),
        maxHoldTime(1.5),
        minPauseTime(0.2),
        maxPauseTime(2.0),
        autoShift(true),
        useMouse(false),
        mouseClickInterval(2.0),
        gen(rd()) {
        lastMouseClick = chrono::steady_clock::now();
    }

    // Нажатие клавиши с проверкой остановки
    bool pressKeyWithCheck(const string& key) {
        if (g_stop_requested) return false;

        WORD vkCode = 0;

        if (key == "W") vkCode = 0x57;
        else if (key == "A") vkCode = 0x41;
        else if (key == "S") vkCode = 0x53;
        else if (key == "D") vkCode = 0x44;
        else if (key == "SPACE") vkCode = VK_SPACE;
        else if (key == "SHIFT") vkCode = VK_SHIFT;
        else if (key == "CTRL") vkCode = VK_CONTROL;
        else return true; // Продолжаем выполнение

        INPUT input = { 0 };
        input.type = INPUT_KEYBOARD;
        input.ki.wVk = vkCode;
        input.ki.dwFlags = 0;

        if (!g_stop_requested) {
            SendInput(1, &input, sizeof(INPUT));
        }

        return !g_stop_requested;
    }

    // Отжатие клавиши
    void releaseKey(const string& key) {
        WORD vkCode = 0;

        if (key == "W") vkCode = 0x57;
        else if (key == "A") vkCode = 0x41;
        else if (key == "S") vkCode = 0x53;
        else if (key == "D") vkCode = 0x44;
        else if (key == "SPACE") vkCode = VK_SPACE;
        else if (key == "SHIFT") vkCode = VK_SHIFT;
        else if (key == "CTRL") vkCode = VK_CONTROL;
        else return;

        INPUT input = { 0 };
        input.type = INPUT_KEYBOARD;
        input.ki.wVk = vkCode;
        input.ki.dwFlags = KEYEVENTF_KEYUP;

        SendInput(1, &input, sizeof(INPUT));
    }

    // Отжать все клавиши
    void releaseAllKeys() {
        lock_guard<mutex> lock(bot_mutex);

        for (const auto& key : keys) {
            releaseKey(key);
        }

        if (autoShift) {
            releaseKey("SHIFT");
        }
    }

    // Клик мыши с проверкой остановки
    bool mouseClickWithCheck(int button = 0) {
        if (g_stop_requested) return false;

        INPUT input = { 0 };
        input.type = INPUT_MOUSE;

        if (button == 0) {
            input.mi.dwFlags = MOUSEEVENTF_LEFTDOWN;
            if (!g_stop_requested) SendInput(1, &input, sizeof(INPUT));

            this_thread::sleep_for(chrono::milliseconds(50));

            input.mi.dwFlags = MOUSEEVENTF_LEFTUP;
            if (!g_stop_requested) SendInput(1, &input, sizeof(INPUT));
        }
        else {
            input.mi.dwFlags = MOUSEEVENTF_RIGHTDOWN;
            if (!g_stop_requested) SendInput(1, &input, sizeof(INPUT));

            this_thread::sleep_for(chrono::milliseconds(50));

            input.mi.dwFlags = MOUSEEVENTF_RIGHTUP;
            if (!g_stop_requested) SendInput(1, &input, sizeof(INPUT));
        }

        return !g_stop_requested;
    }

    // Случайное число в диапазоне
    double randomDouble(double min, double max) {
        uniform_real_distribution<> dis(min, max);
        return dis(gen);
    }

    // Случайный выбор клавиши
    string randomKey() {
        uniform_int_distribution<> dis(0, keys.size() - 1);
        return keys[dis(gen)];
    }

    // Основной цикл бота
    void run() {
        {
            lock_guard<mutex> lock(bot_mutex);
            g_running = true;
            g_stop_requested = false;
        }

        cout << "\nЗапуск бота для Minecraft...\n";
        cout << "Нажмите ESC в этом окне для остановки\n";
        cout << "Или закройте это окно\n";

        // Даем время переключиться в Minecraft
        cout << "Переключитесь в Minecraft в течение 5 секунд...\n";
        for (int i = 5; i > 0; i--) {
            if (g_stop_requested) break;
            cout << i << "... ";
            this_thread::sleep_for(chrono::seconds(1));
        }

        if (g_stop_requested) {
            releaseAllKeys();
            g_running = false;
            return;
        }

        cout << "Старт!\n\n";

        // Зажимаем Shift если нужно
        if (autoShift && !g_stop_requested) {
            pressKeyWithCheck("SHIFT");
            cout << "Shift зажат\n";
        }

        lastMouseClick = chrono::steady_clock::now();

        try {
            while (!g_stop_requested) {
                // Проверяем клик мыши если включено
                if (useMouse && !g_stop_requested) {
                    auto now = chrono::steady_clock::now();
                    auto elapsed = chrono::duration<double>(now - lastMouseClick).count();

                    if (elapsed >= mouseClickInterval && !g_stop_requested) {
                        if (!mouseClickWithCheck(0)) break;
                        cout << "[Мышь] Левый клик\n";
                        lastMouseClick = now;
                    }
                }

                if (g_stop_requested) break;

                // Выбираем случайную клавишу и время удержания
                string key = randomKey();
                double holdTime = randomDouble(minHoldTime, maxHoldTime);

                // Нажимаем клавишу
                cout << "Нажимаю " << key << " на "
                    << fixed << setprecision(2) << holdTime << " сек\n";

                if (!pressKeyWithCheck(key)) break;

                // Ждем указанное время с периодической проверкой остановки
                int steps = static_cast<int>(holdTime * 10); // Проверяем каждые 100 мс
                for (int i = 0; i < steps && !g_stop_requested; i++) {
                    this_thread::sleep_for(chrono::milliseconds(100));
                }

                if (!g_stop_requested) {
                    releaseKey(key);
                }

                if (g_stop_requested) break;

                // Пауза между действиями с периодической проверкой
                double pause = randomDouble(minPauseTime, maxPauseTime);
                int pause_steps = static_cast<int>(pause * 10);
                for (int i = 0; i < pause_steps && !g_stop_requested; i++) {
                    this_thread::sleep_for(chrono::milliseconds(100));
                }

                // Быстрая проверка ESC без блокировки
                if (_kbhit()) {
                    int ch = _getch();
                    if (ch == 27) { // ESC
                        cout << "\nПолучена команда остановки (ESC)\n";
                        g_stop_requested = true;
                        break;
                    }
                }
            }
        }
        catch (const exception& e) {
            cout << "\nОшибка: " << e.what() << "\n";
        }
        catch (...) {
            cout << "\nНеизвестная ошибка\n";
        }

        // Очистка
        releaseAllKeys();

        {
            lock_guard<mutex> lock(bot_mutex);
            g_running = false;
        }

        cout << "\nБот остановлен. Все клавиши отжаты.\n";
        cout << "Нажмите Enter для возврата в меню...";
        cin.ignore();
        cin.get();
    }

    // Настройки через консольный интерфейс
    void showMenu() {
        int choice;

        while (true) {
            system("cls");
            cout << "=== Minecraft Input Bot ===\n";
            cout << "Текущие настройки:\n";
            cout << "1. Время удержания: " << minHoldTime << " - " << maxHoldTime << " сек\n";
            cout << "2. Пауза между нажатиями: " << minPauseTime << " - " << maxPauseTime << " сек\n";
            cout << "3. Авто-Shift: " << (autoShift ? "ВКЛ" : "ВЫКЛ") << "\n";
            cout << "4. Авто-клик мыши: " << (useMouse ? "ВКЛ" : "ВЫКЛ");
            if (useMouse) cout << " (интервал: " << mouseClickInterval << " сек)";
            cout << "\n";
            cout << "5. Список клавиш: ";
            for (const auto& k : keys) cout << k << " ";
            cout << "\n";
            cout << "6. Запустить бота\n";
            cout << "7. Добавить клавишу\n";
            cout << "8. Удалить клавишу\n";
            cout << "9. Выход\n";
            cout << "Выбор: ";

            // Проверка корректного ввода
            if (!(cin >> choice)) {
                cin.clear();
                cin.ignore(10000, '\n');
                continue;
            }

            if (choice == 9) break;

            handleMenuChoice(choice);
        }
    }

private:
    void handleMenuChoice(int choice) {
        switch (choice) {
        case 1:
            cout << "Минимальное время удержания (сек): ";
            if (!(cin >> minHoldTime)) {
                cin.clear();
                cin.ignore(10000, '\n');
                return;
            }
            cout << "Максимальное время удержания (сек): ";
            if (!(cin >> maxHoldTime)) {
                cin.clear();
                cin.ignore(10000, '\n');
                return;
            }
            break;

        case 2:
            cout << "Минимальная пауза (сек): ";
            if (!(cin >> minPauseTime)) {
                cin.clear();
                cin.ignore(10000, '\n');
                return;
            }
            cout << "Максимальная пауза (сек): ";
            if (!(cin >> maxPauseTime)) {
                cin.clear();
                cin.ignore(10000, '\n');
                return;
            }
            break;

        case 3:
            autoShift = !autoShift;
            cout << "Авто-Shift " << (autoShift ? "включен" : "выключен") << "\n";
            this_thread::sleep_for(chrono::seconds(1));
            break;

        case 4:
            useMouse = !useMouse;
            if (useMouse) {
                cout << "Интервал кликов мыши (сек): ";
                if (!(cin >> mouseClickInterval)) {
                    cin.clear();
                    cin.ignore(10000, '\n');
                    useMouse = false;
                }
            }
            cout << "Авто-клик мыши " << (useMouse ? "включен" : "выключен") << "\n";
            this_thread::sleep_for(chrono::seconds(1));
            break;

        case 5:
            cout << "Текущие клавиши: ";
            for (const auto& k : keys) cout << k << " ";
            cout << "\n";
            this_thread::sleep_for(chrono::seconds(2));
            break;

        case 6: {
            // Запуск в отдельном потоке не рекомендуется из-за SendInput
            cout << "Подготовка к запуску...\n";
            this_thread::sleep_for(chrono::seconds(1));
            run();
            break;
        }

        case 7: {
            string newKey;
            cout << "Введите клавишу (W, A, S, D, SPACE, SHIFT, CTRL): ";
            cin >> newKey;

            // Преобразуем в верхний регистр
            for (auto& c : newKey) c = toupper(c);

            vector<string> validKeys = { "W", "A", "S", "D", "SPACE", "SHIFT", "CTRL" };
            bool isValid = false;
            for (const auto& vk : validKeys) {
                if (vk == newKey) {
                    isValid = true;
                    break;
                }
            }

            if (isValid) {
                // Проверяем, нет ли уже такой клавиши
                bool exists = false;
                for (const auto& k : keys) {
                    if (k == newKey) {
                        exists = true;
                        break;
                    }
                }

                if (!exists) {
                    keys.push_back(newKey);
                    cout << "Клавиша добавлена\n";
                }
                else {
                    cout << "Клавиша уже существует\n";
                }
            }
            else {
                cout << "Недопустимая клавиша. Используйте только: ";
                for (const auto& vk : validKeys) cout << vk << " ";
                cout << "\n";
            }
            this_thread::sleep_for(chrono::seconds(1));
            break;
        }

        case 8: {
            string keyToRemove;
            cout << "Введите клавишу для удаления: ";
            cin >> keyToRemove;

            // Преобразуем в верхний регистр
            for (auto& c : keyToRemove) c = toupper(c);

            auto it = find(keys.begin(), keys.end(), keyToRemove);
            if (it != keys.end()) {
                keys.erase(it);
                cout << "Клавиша удалена\n";
            }
            else {
                cout << "Клавиша не найдена\n";
            }
            this_thread::sleep_for(chrono::seconds(1));
            break;
        }

        default:
            cout << "Неверный выбор. Попробуйте снова.\n";
            this_thread::sleep_for(chrono::seconds(1));
            break;
        }
    }
};

// Упрощенный обработчик Ctrl+C
BOOL WINAPI CtrlHandler(DWORD fdwCtrlType) {
    if (fdwCtrlType == CTRL_C_EVENT || fdwCtrlType == CTRL_CLOSE_EVENT) {
        cout << "\n\nПолучен сигнал остановки...\n";
        g_stop_requested = true;

        // Даем время на завершение
        for (int i = 0; i < 50 && g_running; i++) {
            this_thread::sleep_for(chrono::milliseconds(100));
        }

        return TRUE;
    }
    return FALSE;
}

int main() {
    setlocale(LC_ALL, "Russian");
    SetConsoleTitle(L"Minecraft Input Bot");

    // Устанавливаем обработчик Ctrl+C
    if (!SetConsoleCtrlHandler(CtrlHandler, TRUE)) {
        cout << "Предупреждение: Не удалось установить обработчик Ctrl+C\n";
    }

    MinecraftInputBot bot;

    cout << "=== Minecraft Input Bot for C++ ===\n";
    cout << "Имитация ввода клавиш для Minecraft\n";
    cout << "ПРЕДУПРЕЖДЕНИЕ: Используйте только в однопользовательском режиме!\n";
    cout << "Для остановки бота используйте ESC или закройте окно\n\n";

    try {
        bot.showMenu();
    }
    catch (const exception& e) {
        cout << "Критическая ошибка: " << e.what() << "\n";
        system("pause");
    }
    catch (...) {
        cout << "Неизвестная критическая ошибка\n";
        system("pause");
    }

    // Перед выходом убедимся, что все клавиши отжаты
    bot.releaseAllKeys();

    return 0;
}