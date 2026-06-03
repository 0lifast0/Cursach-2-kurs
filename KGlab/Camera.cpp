#include "Camera.h"
#include <windows.h>
#include <GL/GL.h>
#include <GL/glu.h>


void Camera::setPosition(double x, double y, double z)
{
    camX = x;
    camY = y;
    camZ = z;

    camDist = sqrt(x * x + y * y + z * z);

    _fi1 = atan2(y, x);
    _fi2 = atan2(z, sqrt(x * x + y * y));
}

//
void Camera::caclulateCameraPos()
{
    if (cos(_fi2) <= 0)
        camNz = -1;
    else
        camNz = 1;
}
//
void Camera::Zoom(OpenGL* sender, MouseWheelEventArg arg)
{
}

void Camera::MouseMovie(OpenGL* sender, MouseEventArg arg)
{
    if (OpenGL::isKeyPressed('G'))
        return;

    if (mouseX == -1)
    {
        mouseX = arg.x;
        mouseY = arg.y;
        return;
    }
    int dx = mouseX - arg.x;
    int dy = mouseY - arg.y;
    mouseX = arg.x;
    mouseY = arg.y;

    if (drag)
    {
        _fi1 = _fi1 + 0.005 * dx;
        _fi2 = _fi2 - 0.005 * dy;

        caclulateCameraPos();
    }
}

//
void Camera::SetUpCamera()
{
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    // Вычисляем вектор взгляда на основе углов _fi1 и _fi2.
    // Знаки минус нужны, так как углы изначально считались от центра к камере,
    // а теперь мы смотрим ОТ камеры В сторону поля.
    double dirX = -cos(_fi2) * cos(_fi1);
    double dirY = -cos(_fi2) * sin(_fi1);
    double dirZ = -sin(_fi2);

    // Точка, куда мы сейчас смотрим: позиция камеры + вектор направления взгляда
    double targetX = camX + dirX;
    double targetY = camY + dirY;
    double targetZ = camZ + dirZ;

    // Передаем координаты: 1) Где стоим, 2) Куда смотрим, 3) Где "верх" (ось Z)
    gluLookAt(camX, camY, camZ, targetX, targetY, targetZ, 0, 0, camNz);
}
