#define _CRT_SECURE_NO_WARNINGS
#include <GL/glut.h>
#include <cmath>
#include <algorithm>
#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <cstring>

// ======================= 数学工具类 =======================
struct Vec3 {
    double x, y, z;

    Vec3(double x = 0, double y = 0, double z = 0) : x(x), y(y), z(z) {}

    Vec3 operator+(const Vec3& v) const { return Vec3(x + v.x, y + v.y, z + v.z); }
    Vec3 operator-(const Vec3& v) const { return Vec3(x - v.x, y - v.y, z - v.z); }
    Vec3 operator*(double t) const { return Vec3(x * t, y * t, z * t); }
    Vec3 operator*(const Vec3& v) const { return Vec3(x * v.x, y * v.y, z * v.z); }
    Vec3 operator/(double t) const { return Vec3(x / t, y / t, z / t); }

    double dot(const Vec3& v) const { return x * v.x + y * v.y + z * v.z; }
    Vec3 cross(const Vec3& v) const {
        return Vec3(y * v.z - z * v.y, z * v.x - x * v.z, x * v.y - y * v.x);
    }

    double length() const { return sqrt(x * x + y * y + z * z); }
    Vec3 normalize() const {
        double len = length();
        if (len > 0) return *this / len;
        return *this;
    }

    Vec3 reflect(const Vec3& normal) const {
        return *this - normal * 2.0 * this->dot(normal);
    }
};

// ======================= 光线类 =======================
struct Ray {
    Vec3 origin;
    Vec3 direction;

    Ray(const Vec3& o, const Vec3& d) : origin(o), direction(d.normalize()) {}

    Vec3 at(double t) const { return origin + direction * t; }
};

// ======================= 材质类 =======================
struct Material {
    Vec3 color;           // 基础颜色
    double ambient;       // 环境光系数
    double diffuse;       // 漫反射系数
    double specular;      // 镜面反射系数
    double shininess;     // 高光指数
    double reflectivity;  // 反射率

    Material(const Vec3& c = Vec3(1, 1, 1), double amb = 0.1, double diff = 0.7,
        double spec = 0.3, double shin = 32, double refl = 0.0)
        : color(c), ambient(amb), diffuse(diff), specular(spec),
        shininess(shin), reflectivity(refl) {}
};

// ======================= 击中记录 =======================
struct HitRecord {
    double t;
    Vec3 point;
    Vec3 normal;
    Material material;
    bool hit;

    HitRecord() : t(1e18), hit(false) {}
};

// ======================= 物体基类 =======================
class Object {
public:
    Material material;
    virtual bool intersect(const Ray& ray, double tMin, double tMax, HitRecord& rec) const = 0;
    virtual ~Object() {}
};

// ======================= 球体类 =======================
class Sphere : public Object {
public:
    Vec3 center;
    double radius;

    Sphere(const Vec3& c, double r, const Material& m) : center(c), radius(r) {
        material = m;
    }

    bool intersect(const Ray& ray, double tMin, double tMax, HitRecord& rec) const override {
        Vec3 oc = ray.origin - center;
        double a = ray.direction.dot(ray.direction);
        double b = 2.0 * oc.dot(ray.direction);
        double c = oc.dot(oc) - radius * radius;
        double discriminant = b * b - 4 * a * c;

        if (discriminant < 0) return false;

        double sqrtD = sqrt(discriminant);
        double t = (-b - sqrtD) / (2.0 * a);

        if (t < tMin || t > tMax) {
            t = (-b + sqrtD) / (2.0 * a);
            if (t < tMin || t > tMax) return false;
        }

        rec.t = t;
        rec.point = ray.at(t);
        rec.normal = (rec.point - center).normalize();
        rec.material = material;
        rec.hit = true;
        return true;
    }
};

// ======================= 平面类 =======================
class Plane : public Object {
public:
    Vec3 point;
    Vec3 normal;

    Plane(const Vec3& p, const Vec3& n, const Material& m)
        : point(p), normal(n.normalize()) {
        material = m;
    }

    bool intersect(const Ray& ray, double tMin, double tMax, HitRecord& rec) const override {
        double denom = normal.dot(ray.direction);
        if (fabs(denom) < 1e-6) return false;

        double t = (point - ray.origin).dot(normal) / denom;
        if (t < tMin || t > tMax) return false;

        rec.t = t;
        rec.point = ray.at(t);
        rec.normal = denom < 0 ? normal : normal * (-1);
        rec.material = material;
        rec.hit = true;
        return true;
    }
};

// ======================= 光源类 =======================
struct Light {
    Vec3 position;
    Vec3 color;
    double intensity;

    Light(const Vec3& pos, const Vec3& col = Vec3(1, 1, 1), double inten = 1.0)
        : position(pos), color(col), intensity(inten) {}
};

// ======================= 场景类 =======================
class Scene {
public:
    std::vector<Object*> objects;
    std::vector<Light> lights;
    Vec3 ambientLight;

    Scene() : ambientLight(0.1, 0.1, 0.1) {}

    ~Scene() {
        for (auto obj : objects) delete obj;
    }

    void addObject(Object* obj) { objects.push_back(obj); }
    void addLight(const Light& light) { lights.push_back(light); }

    bool intersect(const Ray& ray, double tMin, double tMax, HitRecord& rec) const {
        HitRecord tempRec;
        bool hitAnything = false;
        double closestT = tMax;

        for (const auto& obj : objects) {
            if (obj->intersect(ray, tMin, closestT, tempRec)) {
                hitAnything = true;
                closestT = tempRec.t;
                rec = tempRec;
            }
        }
        return hitAnything;
    }

    bool isInShadow(const Vec3& point, const Vec3& lightPos) const {
        Vec3 toLight = lightPos - point;
        double distToLight = toLight.length();
        Ray shadowRay(point + toLight.normalize() * 0.001, toLight);
        HitRecord rec;
        return intersect(shadowRay, 0.001, distToLight - 0.001, rec);
    }
};

// ======================= 光线追踪器 =======================
class RayTracer {
public:
    Scene* scene;
    int maxDepth;

    RayTracer(Scene* s, int depth = 5) : scene(s), maxDepth(depth) {}

    Vec3 trace(const Ray& ray, int depth = 0) {
        if (depth > maxDepth) return Vec3(0, 0, 0);

        HitRecord rec;
        if (!scene->intersect(ray, 0.001, 1e18, rec)) {
            // 背景色 - 简单渐变
            double t = 0.5 * (ray.direction.y + 1.0);
            return Vec3(0.1, 0.1, 0.15) * (1.0 - t) + Vec3(0.05, 0.05, 0.1) * t;
        }

        Vec3 color(0, 0, 0);
        Material& mat = rec.material;

        // 环境光
        color = color + mat.color * scene->ambientLight * mat.ambient;

        // 对每个光源计算光照
        for (const auto& light : scene->lights) {
            Vec3 toLight = (light.position - rec.point).normalize();

            // 阴影检测
            if (scene->isInShadow(rec.point, light.position)) continue;

            // 漫反射
            double diff = std::max(0.0, rec.normal.dot(toLight));
            color = color + mat.color * light.color * diff * mat.diffuse * light.intensity;

            // 镜面反射 (Blinn-Phong)
            Vec3 viewDir = (ray.origin - rec.point).normalize();
            Vec3 halfDir = (toLight + viewDir).normalize();
            double spec = pow(std::max(0.0, rec.normal.dot(halfDir)), mat.shininess);
            color = color + light.color * spec * mat.specular * light.intensity;
        }

        // 反射
        if (mat.reflectivity > 0 && depth < maxDepth) {
            Vec3 reflectDir = ray.direction.reflect(rec.normal);
            Ray reflectRay(rec.point + reflectDir * 0.001, reflectDir);
            Vec3 reflectColor = trace(reflectRay, depth + 1);
            color = color * (1.0 - mat.reflectivity) + reflectColor * mat.reflectivity;
        }

        // 钳制颜色
        color.x = std::min(1.0, std::max(0.0, color.x));
        color.y = std::min(1.0, std::max(0.0, color.y));
        color.z = std::min(1.0, std::max(0.0, color.z));

        return color;
    }
};

// ======================= 全局变量 =======================
int windowWidth = 800;
int windowHeight = 600;
unsigned char* frameBuffer = nullptr;

// 相机参数
Vec3 cameraPos(5, 3, 8);
Vec3 cameraTarget(0, 1, 0);
Vec3 cameraUp(0, 1, 0);
double fov = 60.0;

// 光源参数
Vec3 lightPos(3, 5, 3);
double lightIntensity = 1.0;

// 场景
Scene* scene = nullptr;
RayTracer* rayTracer = nullptr;

// 交互控制
bool needsUpdate = true;
float rotationAngle = 0.0f;
int renderQuality = 1; // 1 = full, 2 = half, 4 = quarter

// 鼠标控制
bool leftMouseDown = false;
bool rightMouseDown = false;
int lastMouseX, lastMouseY;

// ======================= 初始化场景 =======================
void initScene() {
    if (scene) delete scene;
    if (rayTracer) delete rayTracer;

    scene = new Scene();
    scene->ambientLight = Vec3(0.15, 0.15, 0.15);

    // 地面 (棕色)
    Material floorMat(Vec3(0.55, 0.35, 0.2), 0.2, 0.8, 0.1, 16, 0.1);
    scene->addObject(new Plane(Vec3(0, 0, 0), Vec3(0, 1, 0), floorMat));

    // 后墙 (白色)
    Material wallMat(Vec3(0.9, 0.9, 0.9), 0.2, 0.8, 0.1, 16, 0.05);
    scene->addObject(new Plane(Vec3(0, 0, -3), Vec3(0, 0, 1), wallMat));

    // 左墙 (白色)
    scene->addObject(new Plane(Vec3(-3, 0, 0), Vec3(1, 0, 0), wallMat));

    // 红色球
    Material redMat(Vec3(0.9, 0.1, 0.1), 0.1, 0.7, 0.3, 32, 0.1);
    scene->addObject(new Sphere(Vec3(-1, 1, -1), 1.0, redMat));

    // 蓝色球
    Material blueMat(Vec3(0.1, 0.2, 0.9), 0.1, 0.7, 0.3, 32, 0.1);
    scene->addObject(new Sphere(Vec3(1.2, 0.7, 0.5), 0.7, blueMat));

    // 光源
    scene->lights.clear();
    scene->addLight(Light(lightPos, Vec3(1, 1, 1), lightIntensity));
    // 添加辅助光源
    scene->addLight(Light(Vec3(-2, 4, 5), Vec3(0.6, 0.6, 0.8), 0.4));

    rayTracer = new RayTracer(scene, 5);
}

// ======================= 渲染场景 =======================
void renderScene() {
    if (!frameBuffer) {
        frameBuffer = new unsigned char[windowWidth * windowHeight * 3];
    }

    // 计算相机坐标系
    Vec3 forward = (cameraTarget - cameraPos).normalize();
    Vec3 right = forward.cross(cameraUp).normalize();
    Vec3 up = right.cross(forward).normalize();

    double aspectRatio = (double)windowWidth / windowHeight;
    double fovRad = fov * 3.14159265 / 180.0;
    double halfHeight = tan(fovRad / 2.0);
    double halfWidth = aspectRatio * halfHeight;

    int step = renderQuality;

    for (int j = 0; j < windowHeight; j += step) {
        for (int i = 0; i < windowWidth; i += step) {
            double u = (2.0 * (i + 0.5) / windowWidth - 1.0) * halfWidth;
            double v = (2.0 * (j + 0.5) / windowHeight - 1.0) * halfHeight;

            Vec3 rayDir = forward + right * u + up * v;
            Ray ray(cameraPos, rayDir);

            Vec3 color = rayTracer->trace(ray);

            // Gamma校正
            color.x = pow(color.x, 1.0 / 2.2);
            color.y = pow(color.y, 1.0 / 2.2);
            color.z = pow(color.z, 1.0 / 2.2);

            unsigned char r = (unsigned char)(color.x * 255);
            unsigned char g = (unsigned char)(color.y * 255);
            unsigned char b = (unsigned char)(color.z * 255);

            // 填充像素块
            for (int dy = 0; dy < step && (j + dy) < windowHeight; dy++) {
                for (int dx = 0; dx < step && (i + dx) < windowWidth; dx++) {
                    int idx = ((j + dy) * windowWidth + (i + dx)) * 3;
                    frameBuffer[idx] = r;
                    frameBuffer[idx + 1] = g;
                    frameBuffer[idx + 2] = b;
                }
            }
        }
    }
}

// ======================= 绘制文字 =======================
void drawText(float x, float y, const char* text, void* font = GLUT_BITMAP_HELVETICA_12) {
    glRasterPos2f(x, y);
    while (*text) {
        glutBitmapCharacter(font, *text);
        text++;
    }
}

// ======================= 绘制UI =======================
void drawUI() {
    // 设置正交投影绘制UI
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0, windowWidth, 0, windowHeight);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    // 半透明背景
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(0, 0, 0, 0.7f);
    glBegin(GL_QUADS);
    glVertex2f(5, windowHeight - 5);
    glVertex2f(280, windowHeight - 5);
    glVertex2f(280, windowHeight - 220);
    glVertex2f(5, windowHeight - 220);
    glEnd();
    glDisable(GL_BLEND);

    // 绘制文字
    glColor3f(1, 1, 0);
    drawText(15, windowHeight - 25, "=== Ray Tracing Demo ===", GLUT_BITMAP_HELVETICA_18);

    glColor3f(1, 1, 1);
    drawText(15, windowHeight - 50, "--- Camera Controls ---");
    drawText(15, windowHeight - 70, "W/S: Move Forward/Back");
    drawText(15, windowHeight - 85, "A/D: Move Left/Right");
    drawText(15, windowHeight - 100, "Q/E: Move Up/Down");
    drawText(15, windowHeight - 115, "Mouse Drag: Rotate View");

    drawText(15, windowHeight - 135, "--- Light Controls ---");
    drawText(15, windowHeight - 150, "I/K: Light Up/Down");
    drawText(15, windowHeight - 165, "J/L: Light Left/Right");
    drawText(15, windowHeight - 180, "+/-: Light Intensity");

    drawText(15, windowHeight - 200, "1/2/3: Quality | R: Reset | H: Help");

    // 显示当前参数
    char buf[128];
    glColor3f(0.5f, 1, 0.5f);
    sprintf(buf, "Camera: (%.1f, %.1f, %.1f)", cameraPos.x, cameraPos.y, cameraPos.z);
    drawText(15, 45, buf);
    sprintf(buf, "Light: (%.1f, %.1f, %.1f) Int: %.1f", lightPos.x, lightPos.y, lightPos.z, lightIntensity);
    drawText(15, 25, buf);
    sprintf(buf, "Quality: %s", renderQuality == 1 ? "High" : (renderQuality == 2 ? "Medium" : "Low"));
    drawText(15, 5, buf);

    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
}

// ======================= 显示回调 =======================
void display() {
    if (needsUpdate) {
        renderScene();
        needsUpdate = false;
    }

    glClear(GL_COLOR_BUFFER_BIT);

    // 绘制渲染结果
    glDrawPixels(windowWidth, windowHeight, GL_RGB, GL_UNSIGNED_BYTE, frameBuffer);

    // 绘制UI
    drawUI();

    glutSwapBuffers();
}

// ======================= 窗口大小改变 =======================
void reshape(int w, int h) {
    windowWidth = w;
    windowHeight = h;
    glViewport(0, 0, w, h);

    delete[] frameBuffer;
    frameBuffer = new unsigned char[w * h * 3];
    memset(frameBuffer, 0, w * h * 3);

    needsUpdate = true;
    glutPostRedisplay();
}

// ======================= 键盘回调 =======================
void keyboard(unsigned char key, int x, int y) {
    Vec3 forward = (cameraTarget - cameraPos).normalize();
    Vec3 right = forward.cross(cameraUp).normalize();
    double moveSpeed = 0.5;
    double lightMoveSpeed = 0.5;

    switch (key) {
        // 相机移动
    case 'w':  case 'W':
        cameraPos = cameraPos + forward * moveSpeed;
        cameraTarget = cameraTarget + forward * moveSpeed;
        needsUpdate = true;
        break;
    case 's': case 'S':
        cameraPos = cameraPos - forward * moveSpeed;
        cameraTarget = cameraTarget - forward * moveSpeed;
        needsUpdate = true;
        break;
    case 'a': case 'A':
        cameraPos = cameraPos - right * moveSpeed;
        cameraTarget = cameraTarget - right * moveSpeed;
        needsUpdate = true;
        break;
    case 'd': case 'D':
        cameraPos = cameraPos + right * moveSpeed;
        cameraTarget = cameraTarget + right * moveSpeed;
        needsUpdate = true;
        break;
    case 'q':  case 'Q':
        cameraPos.y += moveSpeed;
        cameraTarget.y += moveSpeed;
        needsUpdate = true;
        break;
    case 'e': case 'E':
        cameraPos.y -= moveSpeed;
        cameraTarget.y -= moveSpeed;
        needsUpdate = true;
        break;

        // 光源移动
    case 'i': case 'I':
        lightPos.y += lightMoveSpeed;
        initScene();
        needsUpdate = true;
        break;
    case 'k': case 'K':
        lightPos.y -= lightMoveSpeed;
        initScene();
        needsUpdate = true;
        break;
    case 'j': case 'J':
        lightPos.x -= lightMoveSpeed;
        initScene();
        needsUpdate = true;
        break;
    case 'l': case 'L':
        lightPos.x += lightMoveSpeed;
        initScene();
        needsUpdate = true;
        break;

        // 光源强度
    case '+':  case '=':
        lightIntensity += 0.1;
        if (lightIntensity > 3.0) lightIntensity = 3.0;
        initScene();
        needsUpdate = true;
        break;
    case '-': case '_':
        lightIntensity -= 0.1;
        if (lightIntensity < 0.1) lightIntensity = 0.1;
        initScene();
        needsUpdate = true;
        break;

        // 渲染质量
    case '1':
        renderQuality = 1;
        needsUpdate = true;
        std::cout << "Quality: High (1x1)\n";
        break;
    case '2':
        renderQuality = 2;
        needsUpdate = true;
        std::cout << "Quality: Medium (2x2)\n";
        break;
    case '3':
        renderQuality = 4;
        needsUpdate = true;
        std::cout << "Quality: Low (4x4)\n";
        break;

        // 重置
    case 'r':  case 'R':
        cameraPos = Vec3(5, 3, 8);
        cameraTarget = Vec3(0, 1, 0);
        lightPos = Vec3(3, 5, 3);
        lightIntensity = 1.0;
        initScene();
        needsUpdate = true;
        std::cout << "Reset to default\n";
        break;

        // 帮助
    case 'h':  case 'H':
        std::cout << "\n";
        std::cout << "============================================\n";
        std::cout << "         Ray Tracing Demo - Help\n";
        std::cout << "============================================\n";
        std::cout << " Camera Controls:\n";
        std::cout << "   W/S     - Move forward/backward\n";
        std::cout << "   A/D     - Move left/right\n";
        std::cout << "   Q/E     - Move up/down\n";
        std::cout << "   Mouse   - Drag to rotate view\n";
        std::cout << "\n";
        std::cout << " Light Controls:\n";
        std::cout << "   I/K     - Move light up/down\n";
        std::cout << "   J/L     - Move light left/right\n";
        std::cout << "   +/-     - Adjust light intensity\n";
        std::cout << "\n";
        std::cout << " Other:\n";
        std::cout << "   1/2/3   - Render quality (High/Med/Low)\n";
        std::cout << "   R       - Reset scene\n";
        std::cout << "   ESC     - Exit\n";
        std::cout << "============================================\n\n";
        break;

    case 27: // ESC
        exit(0);
        break;
    }

    glutPostRedisplay();
}

// ======================= 鼠标按键???调 =======================
void mouse(int button, int state, int x, int y) {
    if (button == GLUT_LEFT_BUTTON) {
        leftMouseDown = (state == GLUT_DOWN);
        lastMouseX = x;
        lastMouseY = y;
    }
    if (button == GLUT_RIGHT_BUTTON) {
        rightMouseDown = (state == GLUT_DOWN);
        lastMouseX = x;
        lastMouseY = y;
    }
}

// ======================= 鼠标移动回调 =======================
void motion(int x, int y) {
    int dx = x - lastMouseX;
    int dy = y - lastMouseY;

    if (leftMouseDown) {
        // 旋转相机
        double sensitivity = 0.01;

        Vec3 forward = cameraTarget - cameraPos;
        double dist = forward.length();
        forward = forward.normalize();

        Vec3 right = forward.cross(cameraUp).normalize();
        Vec3 up = right.cross(forward).normalize();

        // 水平旋转
        double yaw = -dx * sensitivity;
        Vec3 newForward;
        newForward.x = forward.x * cos(yaw) - forward.z * sin(yaw);
        newForward.y = forward.y;
        newForward.z = forward.x * sin(yaw) + forward.z * cos(yaw);

        // 垂直旋转
        double pitch = -dy * sensitivity;
        right = newForward.cross(cameraUp).normalize();

        Vec3 finalForward;
        finalForward = newForward * cos(pitch) + up * sin(pitch);
        finalForward = finalForward.normalize();

        cameraTarget = cameraPos + finalForward * dist;

        needsUpdate = true;
        glutPostRedisplay();
    }

    if (rightMouseDown) {
        // 移动光源
        lightPos.x += dx * 0.05;
        lightPos.y -= dy * 0.05;
        initScene();
        needsUpdate = true;
        glutPostRedisplay();
    }

    lastMouseX = x;
    lastMouseY = y;
}

// ======================= 空闲回调 =======================
void idle() {
    // 可以在这里添加动画
}

// ======================= 打印说明 =======================
void printInstructions() {
    std::cout << "\n";
    std::cout << "╔══════════════════════════════════════════════════════════╗\n";
    std::cout << "║           Ray Tracing - 光线追踪渲染器                   ║\n";
    std::cout << "╠══════════════════════════════════════════════════════════╣\n";
    std::cout << "║  场景:  房间角落里的两个球 (红色和蓝色)                   ║\n";
    std::cout << "║        白色墙面, 棕色地面                                ║\n";
    std::cout << "╠══════════════════════════════════════════════════════════╣\n";
    std::cout << "║  相机控制:                                                ║\n";
    std::cout << "║    W/S/A/D  - 前后左右移动                               ║\n";
    std::cout << "║    Q/E      - 上下移动                                   ║\n";
    std::cout << "║    鼠标拖动 - 旋转视角                                   ║\n";
    std::cout << "╠══════════════════════════════════════════════════════════╣\n";
    std::cout << "║  光源控制:                                               ║\n";
    std::cout << "║    I/K/J/L  - 移动光源位置                               ║\n";
    std::cout << "║    +/-      - 调节光源强度                               ║\n";
    std::cout << "║    右键拖动 - 移动光源                                   ║\n";
    std::cout << "╠══════════════════════════════════════════════════════════╣\n";
    std::cout << "║  其他:                                                    ║\n";
    std::cout << "║    1/2/3    - 切换渲染质量 (高/中/低)                    ║\n";
    std::cout << "║    R        - 重置场景                                   ║\n";
    std::cout << "║    H        - 显示帮助                                   ║\n";
    std::cout << "║    ESC      - 退出程序                                   ║\n";
    std::cout << "╚══════════════════════════════════════════════════════════╝\n";
    std::cout << "\n";
    std::cout << ">>> 正在渲染初始场景，请稍候...\n\n";
}

// ======================= 主函数 =======================

int writePpm(const char* outputPath) {
    std::ofstream image(outputPath, std::ios::binary);
    if (!image) {
        std::cerr << "Cannot open image output: " << outputPath << '\n';
        return 1;
    }

    initScene();
    renderScene();
    image << "P6\n" << windowWidth << " " << windowHeight << "\n255\n";
    const int rowBytes = windowWidth * 3;
    for (int row = windowHeight - 1; row >= 0; --row) {
        const auto* pixels = reinterpret_cast<const char*>(frameBuffer + row * rowBytes);
        image.write(pixels, rowBytes);
    }
    image.close();
    if (!image) {
        std::cerr << "Failed to write image: " << outputPath << '\n';
        return 1;
    }
    return 0;
}

int main(int argc, char** argv) {
    if (argc > 1 && std::string(argv[1]) == "--render-ppm") {
        if (argc != 3) {
            std::cerr << "Usage: cpu_ray_tracer --render-ppm <output.ppm>\n";
            return 2;
        }
        return writePpm(argv[2]);
    }
    printInstructions();

    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(windowWidth, windowHeight);
    glutInitWindowPosition(100, 100);
    glutCreateWindow("Ray Tracing - Press H for Help");

    glClearColor(0, 0, 0, 1);

    // 初始化场景
    initScene();

    // 分配帧缓冲
    frameBuffer = new unsigned char[windowWidth * windowHeight * 3];
    memset(frameBuffer, 0, windowWidth * windowHeight * 3);

    // 注册回调
    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutMouseFunc(mouse);
    glutMotionFunc(motion);
    glutIdleFunc(idle);

    glutMainLoop();

    // 清理
    delete[] frameBuffer;
    delete scene;
    delete rayTracer;

    return 0;
}
