#include "Render.h"
#include "GUItextRectangle.h"

#include <windows.h>
#include <GL/gl.h>
#include <GL/glu.h>
#include <iomanip>
#include <iostream>
#include <sstream>

#include <filesystem>
#include <vector>
#include <string>
#include <cmath>
#include <ctime>

#ifdef _DEBUG
#include <Debugapi.h>
struct debug_print
{
    template <class C> debug_print& operator<<(const C& a)
    {
        OutputDebugStringA((std::stringstream() << a).str().c_str());
        return *this;
    }
} debout;
#else
struct debug_print
{
    template <class C> debug_print& operator<<(const C& a)
    {
        return *this;
    }
} debout;
#endif

// Библиотека для разгрузки изображений
// https://github.com/nothings/stb
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

// Внутренняя логика "движка"
#include "MyOGL.h"
extern OpenGL gl;
#include "Camera.h"
Camera camera;

bool texturing = true;

std::vector<GLuint> bot_textures;
int current_bot_face = 0;

enum GameState { USER_TURN, BOT_TURN, GAME_OVER };

GameState current_state = USER_TURN;
int board[9] = { 0 };   // 0 - пусто, 1 - крестик, 2 - нолик
int user_figure = 1;
int bot_figure = 2;
int move_counter = 0;
int bot_choice = -1;
int winning_line_index = -1;

// Выигрышные комбинации
const int win_lines[8][3] = {
    {0, 1, 2}, {3, 4, 5}, {6, 7, 8},
    {0, 3, 6}, {1, 4, 7}, {2, 5, 8},
    {0, 4, 8}, {2, 4, 6}
};

void reset_game()
{
    for (int i = 0; i < 9; ++i) {
        board[i] = 0;
    }
    winning_line_index = -1;
    move_counter = 0;
    bot_choice = -1;

    user_figure == 1 ? current_state = USER_TURN : current_state = BOT_TURN;
}

void change_sides()
{
    int temp = user_figure;
    user_figure = bot_figure;
    bot_figure = temp;
    reset_game();
}

void check_win()
{
    if (move_counter > 4) {
        for (int i = 0; i < 8; ++i) {
            int a = win_lines[i][0];
            int b = win_lines[i][1];
            int c = win_lines[i][2];

            if (board[a] != 0 && board[a] == board[b] && board[a] == board[c]) {
                current_state = GAME_OVER;
                winning_line_index = i;
                return;
            }
        }

        if (move_counter >= 9) {
            current_state = GAME_OVER;
            winning_line_index = -1;
        }
    } 

}


void switchModes(OpenGL* sender, KeyEventArg arg)
{
    // Конвертируем код клавиши в букву
    auto key = LOWORD(MapVirtualKeyA(arg.key, MAPVK_VK_TO_CHAR));

    // 1. Глобальные команды (обрабатываются всегда)
    switch (key)
    {
    case 'X': // Следующее лицо
        if (!bot_textures.empty()) {
            current_bot_face = (current_bot_face + 1) % bot_textures.size();
        }
        break;
    case 'Z': // Предыдущее лицо
        if (!bot_textures.empty()) {
            current_bot_face = (current_bot_face - 1 + bot_textures.size()) % bot_textures.size();
        }
        break;
    case 'R': // Рестарт
        reset_game();
        break;
    case 'S': // Смена сторон
        change_sides();
        break;
    }

    if (current_state != USER_TURN) return;


    if (key >= '1' && key <= '9') {
        int index = key - '1';

        if (board[index] == 0) {
            board[index] = user_figure;
            move_counter++;
            check_win();

            if (current_state != GAME_OVER) {
                current_state = BOT_TURN;
            }
        }
    }
}
// ID для текстуры
//GLuint texId;
GuiTextRectangle text;


void draw_Digit(int digit, float x, float y)
{
    glColor3f(0.3, 0.3, 0.3);
    glLineWidth(2.0);

    float w = 0.15;
    float h = 0.25;

    glPushMatrix();

    // Сдвиг локальной систему координат в центр ячейки
    glTranslatef(x, y, 0.0);
    // Поворот на 90 градусов (пользоватьель на оси y)
    glRotatef(90.0, 0.0, 0.0, 1.0);

    glBegin(GL_LINE_STRIP);
    switch (digit)
    {
    case 1:
        glVertex3f(-w / 2, h / 2, 0.0);
        glVertex3f(0.0, h, 0.0);
        glVertex3f(0.0, -h, 0.0);
        break;
    case 2:
        glVertex3f(-w, h, 0.0); glVertex3f(w, h, 0.0);
        glVertex3f(w, 0.0, 0.0); glVertex3f(-w, 0.0, 0.0);
        glVertex3f(-w, -h, 0.0); glVertex3f(w, -h, 0.0);
        break;
    case 3:
        glVertex3f(-w, h, 0.0); glVertex3f(w, h, 0.0);
        glVertex3f(w, -h, 0.0); glVertex3f(-w, -h, 0.0);
        glEnd(); glBegin(GL_LINE_STRIP);
        glVertex3f(-w, 0.0, 0.0); glVertex3f(w, 0.0, 0.0);
        break;
    case 4:
        glVertex3f(-w, h, 0.0); glVertex3f(-w, 0.0, 0.0);
        glVertex3f(w, 0.0, 0.0);
        glEnd(); glBegin(GL_LINE_STRIP);
        glVertex3f(w, h, 0.0); glVertex3f(w, -h, 0.0);
        break;
    case 5:
        glVertex3f(w, h, 0.0); glVertex3f(-w, h, 0.0);
        glVertex3f(-w, 0.0, 0.0); glVertex3f(w, 0.0, 0.0);
        glVertex3f(w, -h, 0.0); glVertex3f(-w, -h, 0.0);
        break;
    case 6:
        glVertex3f(w, h, 0.0); glVertex3f(-w, h, 0.0);
        glVertex3f(-w, -h, 0.0); glVertex3f(w, -h, 0.0);
        glVertex3f(w, 0.0, 0.0); glVertex3f(-w, 0.0, 0.0);
        break;
    case 7:
        glVertex3f(-w, h, 0.0); glVertex3f(w, h, 0.0);
        glVertex3f(0.0, -h, 0.0);
        break;
    case 8:
        glVertex3f(-w, 0.0, 0.0); glVertex3f(-w, h, 0.0);
        glVertex3f(w, h, 0.0); glVertex3f(w, -h, 0.0);
        glVertex3f(-w, -h, 0.0); glVertex3f(-w, 0.0, 0.0);
        glVertex3f(w, 0.0, 0.0);
        break;
    case 9:
        glVertex3f(w, -h, 0.0); glVertex3f(w, h, 0.0);
        glVertex3f(-w, h, 0.0); glVertex3f(-w, 0.0, 0.0);
        glVertex3f(w, 0.0, 0.0);
        break;
    }
    glEnd();

    // Возвращаем матрицу в исходное состояние
    glPopMatrix();
}

void draw_cross(float x, float y)
{
    glColor3f(1.0, 0.0, 0.0);
    glLineWidth(3.0);

    glBegin(GL_LINES);
    glVertex3f(x - 0.3, y + 0.3, 0.0);
    glVertex3f(x + 0.3, y - 0.3, 0.0);
    glVertex3f(x - 0.3, y - 0.3, 0.0);
    glVertex3f(x + 0.3, y + 0.3, 0.0);
    glEnd();
}

void draw_circle(float x, float y)
{
    glColor3f(0.0, 1.0, 0.0);
    glLineWidth(3.0);

    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < 30; i++)
    {
        float theta = 2.0 * 3.1415926 * float(i) / 30.0;
        float cx = 0.3 * cosf(theta);
        float cy = 0.3 * sinf(theta);
        glVertex3f(x + cx, y + cy, 0.0);
    }
    glEnd();
}

void bot_brain()
{
    int empty_cells[9];
    int empty_count = 0;

    // Сбор свободных ячеек
    for (int i = 0; i < 9; ++i) {
        if (board[i] == 0) {
            empty_cells[empty_count] = i;
            empty_count++;
        }
    }

    // Выбор ячейки
    if (empty_count > 0) {
        int random_index = rand() % empty_count;
        bot_choice = empty_cells[random_index];

        board[bot_choice] = bot_figure;
        move_counter++;
        check_win();

        if (current_state != GAME_OVER) {
            current_state = USER_TURN;
        }
    }
}

// Выполняется один раз перед первым рендером
void initRender()
{
    srand((unsigned int)time(NULL));

    //==============НАСТРОЙКА ТЕКСТУР================
    // 4 байта на хранение пикселя
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);

    // Включает автоматический переворот текстур при загрузке
    stbi_set_flip_vertically_on_load(true);

    // Просмотр папки "bot_face"
    std::string folder_path = "bot_face";
    if (std::filesystem::exists(folder_path))
    {
        for (const auto& entry : std::filesystem::directory_iterator(folder_path))
        {
            if (entry.is_regular_file())
            {
                std::string file_path = entry.path().string();

                if (file_path.find(".png") != std::string::npos || file_path.find(".jpg") != std::string::npos)
                {
                    int x, y, n;
                    unsigned char* data = stbi_load(file_path.c_str(), &x, &y, &n, 4);

                    if (data)
                    {
                        GLuint temp_id;
                        glGenTextures(1, &temp_id);
                        glBindTexture(GL_TEXTURE_2D, temp_id);

                        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, x, y, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);

                        // Настройки фильтрации применяются к текущей привязанной текстуре (temp_id)
                        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
                        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
                        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
                        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);

                        bot_textures.push_back(temp_id); // Сохраняем сгенерированный ID в массив
                        stbi_image_free(data);
                    }
                }
            }
        }
    }

    gl.KeyDownEvent.reaction(switchModes);
    // Настройка режима наложения текстур
    glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    // GL_REPLACE -- полная замена политога текстурой
    // Настройка тайлинга
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

    // Настройка фильтрации
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    //======================================================

    //================НАСТРОЙКА КАМЕРЫ======================
    camera.caclulateCameraPos();

    // Привязываем камеру к событиям "движка"
    gl.WheelEvent.reaction(&camera, &Camera::Zoom);
    gl.MouseMovieEvent.reaction(&camera, &Camera::MouseMovie);
    gl.MouseLeaveEvent.reaction(&camera, &Camera::MouseLeave);
    gl.MouseLdownEvent.reaction(&camera, &Camera::MouseStartDrag);
    gl.MouseLupEvent.reaction(&camera, &Camera::MouseStopDrag);
    //========================================================
    //====================Прочее==============================
    text.setSize(512, 180);
    //========================================================

    camera.setPosition(3.740, 0.0, 1.717);
}

void Render(double delta_time)
{
    glEnable(GL_DEPTH_TEST);

    camera.SetUpCamera();

    if (current_state == BOT_TURN) {
        bot_brain();
    }
    glDisable(GL_BLEND);


    //=============НАСТРОЙКА МАТЕРИАЛА==============

    // Настройка материала, все что рисуется ниже будет иметь этот материал.
    // Массивы с настройками материала
    float amb[] = {0.2, 0.2, 0.1, 1.};
    float dif[] = {0.4, 0.65, 0.5, 1.};
    float spec[] = {0.9, 0.8, 0.3, 1.};
    float sh = 0.2 * 256;

    // Фоновая
    glMaterialfv(GL_FRONT, GL_AMBIENT, amb);
    // Дифузная
    glMaterialfv(GL_FRONT, GL_DIFFUSE, dif);
    // Зеркальная
    glMaterialfv(GL_FRONT, GL_SPECULAR, spec);
    // Размер блика
    glMaterialf(GL_FRONT, GL_SHININESS, sh);

    // Сглаживание освещения
    glShadeModel(GL_SMOOTH); // закраска по Гуро
                             //(GL_SMOOTH - плоская закраска)

    //============ РИСОВАТЬ ТУТ ==============

    glColor3f(0.0, 0.0, 1.0);
    glLineWidth(2.0);

    // Отрисовка сетки (центр - 0:0, 1 клетка - 1:1)
    glBegin(GL_LINES);

    for (float x = -1.5; x <= 1.51; x += 1.0) {
        glVertex3f(x, -1.5, 0.0);
        glVertex3f(x, 1.5, 0.0);
    }


    for (float y = -1.5; y <= 1.51; y += 1.0) {
        glVertex3f(-1.5, y, 0.0);
        glVertex3f(1.5, y, 0.0);
    }

    glEnd();


    glLineWidth(1.0);
    glDisable(GL_TEXTURE_2D);


    //Отрисовка фигур (крестиков, ноликов и цифр)

    for (int i = 0; i < 9; ++i) {
        // Вычисляем координаты центра конкретной ячейки
        float cell_x = (i / 3 - 1) * 1.0; 
        float cell_y = (i % 3 - 1) * 1.0; 

        // Проверяем, что находится в массиве
        if (board[i] == 0) {
            draw_Digit(i + 1, cell_x, cell_y);
        } else if (board[i] == 1) {
            draw_cross(cell_x, cell_y);
        } else if (board[i] == 2) {
            draw_circle(cell_x, cell_y);
        }
    }

    // Отрисовка победной линии
    if (current_state == GAME_OVER && winning_line_index != -1)
    {
        glColor3f(0.6, 0.0, 0.7);
        glLineWidth(7.0);

        int start_cell = win_lines[winning_line_index][0];
        int end_cell = win_lines[winning_line_index][2];

        float start_x = (start_cell / 3 - 1) * 1.0;
        float start_y = (start_cell % 3 - 1) * 1.0;
        float end_x = (end_cell / 3 - 1) * 1.0;
        float end_y = (end_cell % 3 - 1) * 1.0;

        glBegin(GL_LINES);
        glVertex3f(start_x, start_y, 0);
        glVertex3f(end_x, end_y, 0);
        glEnd();
    }

    // Привязывая лица
    if (texturing) {
        glEnable(GL_TEXTURE_2D);
        if (!bot_textures.empty()) {
            glBindTexture(GL_TEXTURE_2D, bot_textures[current_bot_face]);
        }
    }

    glColor3f(1.0, 1.0, 1.0);
    glBegin(GL_QUADS);

    glTexCoord2d(0.0, 0.0);
    glVertex3f(-3, -1.5, 0);

    glTexCoord2d(1.0, 0.0);
    glVertex3f(-3, 1.5, 0);

    glTexCoord2d(1.0, 1.0);
    glVertex3f(-3, 1.5, 3);

    glTexCoord2d(0.0, 1.0);
    glVertex3f(-3, -1.5, 3);

    glEnd();
    glDisable(GL_TEXTURE_2D);

    //===============================================

    //================Сообщение в верхнем левом углу=======================

    // Переключаемся на матрицу проекции
    glMatrixMode(GL_PROJECTION);
    // Сохраняем текущую матрицу проекции с перспективным преобразованием
    glPushMatrix();
    // Загружаем единичную матрицу в матрицу проекции
    glLoadIdentity();

    // Устанавливаем матрицу параллельной проекции
    glOrtho(0, gl.getWidth() - 1, 0, gl.getHeight() - 1, 0, 1);

    // Переключаемся на матрицу MODELVIEW
    glMatrixMode(GL_MODELVIEW);
    // Сохраняем матрицу
    glPushMatrix();
    // Сбрасываем все трансформации и настройки камеры загрузкой единичной матрицы
    glLoadIdentity();

    // Нарисованное тут находится в 2D системе координат
    // Нижний левый угол окна - точка (0,0)
    // Верхний правый угол (ширина_окна - 1, высота_окна - 1)

    std::wstringstream ss;
    ss << std::fixed << std::setprecision(3)
        << (user_figure == 1 ? L"Вы - крестики\n": L"Вы - нолики\n")
        << L"1-9 - позиция, для установки крестика/нолика\n"
        << L"R - рестарт\n"
        << L"S - смена сторон (автоматический рестарт)\n"
        << L"Z/X - смена лица бота";

    text.setPosition(10, gl.getHeight() - 10 - 180);
    text.setText(ss.str().c_str());
    text.Draw();

    // Восстанавливаем матрицу проекции на перспективу, которую сохраняли ранее.
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();
}