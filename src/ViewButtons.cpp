#include "PlayerCamera.h"

#include <iostream>
#include <string>

//req: four visible view buttons (top, front, side, perspective)

// one button on screen (window pixels, from top left)
struct ViewButton {
    const char* label;
    ViewMode    mode;
    float       x, y, w, h;
};

ViewButton g_buttons[4] = {
    { "TOP",   VIEW_TOP,         15.0f,  15.0f, 110.0f, 40.0f },
    { "FRONT", VIEW_FRONT,       135.0f, 15.0f, 110.0f, 40.0f },
    { "SIDE",  VIEW_SIDE,        255.0f, 15.0f, 110.0f, 40.0f },
    { "PERSP", VIEW_PERSPECTIVE, 375.0f, 15.0f, 110.0f, 40.0f },
};

// tiny 5x7 pixel letters for the button names ('#' = filled pixel)
struct Letter {
    char        c;
    const char* rows[7];
};

const Letter LETTERS[] = {
    { 'T', { "#####", "..#..", "..#..", "..#..", "..#..", "..#..", "..#.." } },
    { 'O', { ".###.", "#...#", "#...#", "#...#", "#...#", "#...#", ".###." } },
    { 'P', { "####.", "#...#", "#...#", "####.", "#....", "#....", "#...." } },
    { 'F', { "#####", "#....", "#....", "####.", "#....", "#....", "#...." } },
    { 'R', { "####.", "#...#", "#...#", "####.", "#.#..", "#..#.", "#...#" } },
    { 'N', { "#...#", "##..#", "#.#.#", "#..##", "#...#", "#...#", "#...#" } },
    { 'S', { ".####", "#....", "#....", ".###.", "....#", "....#", "####." } },
    { 'I', { "#####", "..#..", "..#..", "..#..", "..#..", "..#..", "#####" } },
    { 'D', { "####.", "#...#", "#...#", "#...#", "#...#", "#...#", "####." } },
    { 'E', { "#####", "#....", "#....", "####.", "#....", "#....", "#####" } },
};

const float PIXEL_SIZE = 3.0f;  // one letter pixel = 3x3 screen pixels

// simple 2d shader: a unit square moved and stretched to a rectangle
const char* buttonVertexShader = R"(
#version 330 core
layout (location = 0) in vec2 aPos;
uniform vec4 u_Rect;   // x, y, width, height in screen space (-1 to 1)
void main()
{
    gl_Position = vec4(u_Rect.xy + aPos * u_Rect.zw, 0.0, 1.0);
}
)";

const char* buttonFragmentShader = R"(
#version 330 core
uniform vec3 u_Color;
out vec4 FragColor;
void main()
{
    FragColor = vec4(u_Color, 1.0);
}
)";

GLuint g_buttonProgram = 0;
GLuint g_buttonVao     = 0;
GLuint g_buttonVbo     = 0;
GLint  g_locRect       = -1;
GLint  g_locColor      = -1;
float  g_windowW       = 1.0f;
float  g_windowH       = 1.0f;

GLuint compileButtonShader(GLenum type, const char* source)
{
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);

    GLint ok;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[1024];
        glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
        std::cerr << "Button shader error:\n" << log << std::endl;
    }
    return shader;
}

void initViewButtons()
{
    GLuint vs = compileButtonShader(GL_VERTEX_SHADER, buttonVertexShader);
    GLuint fs = compileButtonShader(GL_FRAGMENT_SHADER, buttonFragmentShader);

    g_buttonProgram = glCreateProgram();
    glAttachShader(g_buttonProgram, vs);
    glAttachShader(g_buttonProgram, fs);
    glLinkProgram(g_buttonProgram);
    glDeleteShader(vs);
    glDeleteShader(fs);

    g_locRect  = glGetUniformLocation(g_buttonProgram, "u_Rect");
    g_locColor = glGetUniformLocation(g_buttonProgram, "u_Color");

    // unit square made of two triangles
    const float square[] = {
        0.0f, 0.0f,  1.0f, 0.0f,  1.0f, 1.0f,
        0.0f, 0.0f,  1.0f, 1.0f,  0.0f, 1.0f,
    };

    glGenVertexArrays(1, &g_buttonVao);
    glGenBuffers(1, &g_buttonVbo);

    glBindVertexArray(g_buttonVao);
    glBindBuffer(GL_ARRAY_BUFFER, g_buttonVbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(square), square, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

// draw one filled rectangle given in window pixels
void drawRect(float x, float y, float w, float h, glm::vec3 color)
{
    // window pixels -> screen space (-1 to 1, y goes up)
    float ndcX = x / g_windowW * 2.0f - 1.0f;
    float ndcY = 1.0f - (y + h) / g_windowH * 2.0f;
    float ndcW = w / g_windowW * 2.0f;
    float ndcH = h / g_windowH * 2.0f;

    glUniform4f(g_locRect, ndcX, ndcY, ndcW, ndcH);
    glUniform3f(g_locColor, color.r, color.g, color.b);
    glDrawArrays(GL_TRIANGLES, 0, 6);
}

void drawText(const std::string& text, float x, float y, glm::vec3 color)
{
    for (size_t i = 0; i < text.size(); ++i) {
        for (const Letter& letter : LETTERS) {
            if (letter.c != text[i]) continue;

            float letterX = x + i * 6.0f * PIXEL_SIZE;  // 5 pixels + 1 gap
            for (int row = 0; row < 7; ++row)
                for (int col = 0; col < 5; ++col)
                    if (letter.rows[row][col] == '#')
                        drawRect(letterX + col * PIXEL_SIZE, y + row * PIXEL_SIZE,
                                 PIXEL_SIZE, PIXEL_SIZE, color);
        }
    }
}

bool isMouseOver(const ViewButton& b, double mouseX, double mouseY)
{
    return mouseX >= b.x && mouseX <= b.x + b.w &&
           mouseY >= b.y && mouseY <= b.y + b.h;
}

void drawViewButtons()
{
    GLFWwindow* window = glfwGetCurrentContext();

    int w, h;
    glfwGetWindowSize(window, &w, &h);
    if (w == 0 || h == 0) return;
    g_windowW = static_cast<float>(w);
    g_windowH = static_cast<float>(h);

    double mouseX, mouseY;
    glfwGetCursorPos(window, &mouseX, &mouseY);

    // remember the scene shader so we can switch back to it
    GLint sceneProgram;
    glGetIntegerv(GL_CURRENT_PROGRAM, &sceneProgram);

    // buttons are drawn on top of everything
    glDisable(GL_DEPTH_TEST);
    glUseProgram(g_buttonProgram);
    glBindVertexArray(g_buttonVao);

    for (const ViewButton& b : g_buttons) {
        // perspective is lit while in third person
        bool active = (b.mode == VIEW_PERSPECTIVE) ? (g_thirdPerson && g_viewMode == VIEW_NORMAL)
                                                   : (g_viewMode == b.mode);
        bool hover  = isMouseOver(b, mouseX, mouseY);

        glm::vec3 border = active ? glm::vec3(0.95f, 0.25f, 0.20f) : glm::vec3(0.55f);
        glm::vec3 fill   = active ? glm::vec3(0.45f, 0.05f, 0.05f)
                         : hover  ? glm::vec3(0.22f)
                                  : glm::vec3(0.10f);

        drawRect(b.x, b.y, b.w, b.h, border);
        drawRect(b.x + 2.0f, b.y + 2.0f, b.w - 4.0f, b.h - 4.0f, fill);

        // centre the label inside the button
        std::string label = b.label;
        float textW = label.size() * 6.0f * PIXEL_SIZE - PIXEL_SIZE;
        float textH = 7.0f * PIXEL_SIZE;
        drawText(label, b.x + (b.w - textW) * 0.5f, b.y + (b.h - textH) * 0.5f,
                 glm::vec3(0.95f));
    }

    glBindVertexArray(0);
    glUseProgram(sceneProgram);
    glEnable(GL_DEPTH_TEST);
}

// returns true when a button was clicked
bool clickViewButton(double mouseX, double mouseY)
{
    for (const ViewButton& b : g_buttons) {
        if (isMouseOver(b, mouseX, mouseY)) {
            setViewMode(b.mode);
            return true;
        }
    }
    return false;
}

void destroyViewButtons()
{
    glDeleteVertexArrays(1, &g_buttonVao);
    glDeleteBuffers(1, &g_buttonVbo);
    glDeleteProgram(g_buttonProgram);
}
