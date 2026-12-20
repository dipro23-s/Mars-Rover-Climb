#include <OpenGL/gl.h>
#include <OpenGL/OpenGL.h>
#include <GLUT/glut.h>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <dlfcn.h>
#include <initializer_list>
#include <map>
#include <objc/runtime.h>

constexpr int SceneWidth = 1200;
constexpr int SceneHeight = 675;
constexpr int DefaultWindowWidth = 1600;
constexpr int DefaultWindowHeight = 900;
constexpr double StartingX = 250.0;
constexpr double WheelRadius = 25.0;
constexpr double ExpandedWheelRadius = WheelRadius * 1.30;
constexpr double WheelTransitionSeconds = 0.50;
constexpr double ExpandedSpeedRatio = 0.87;
constexpr double ExpandedGripRatio = 1.08;
constexpr double AxleSeparation = 120.0;
constexpr double HalfAxle = AxleSeparation / 2.0;
constexpr int TerrainStep = 3;
constexpr double RockSpacing = 122.0;
constexpr double FullTurn = 6.283185307179586;
constexpr double DegreesPerRadian = 360.0 / FullTurn;
constexpr double WorldUnitsPerMeter = 20.0;

struct DriveTuning {
    double gravity, traction, forwardThrust, brakeForce;
    double rollingResistance, drag, forwardLimit;
};

constexpr DriveTuning MarsDrive = {327.6, 1.0, 271.25, 540.0, 12.0, 0.37, 396.5};
constexpr double ReverseSpeedRatio = 0.80;
constexpr double ReverseThrustRatio = 0.90;
constexpr double MaxBackwardSpeed = MarsDrive.forwardLimit * ReverseSpeedRatio;
constexpr double LowGravityFactor = 0.30;
constexpr double FirstGravityZone = StartingX + 1020.0;
constexpr double GravityZoneSpacing = 3720.0;
constexpr double GravityZoneLength = 960.0;
constexpr double GravityTransition = 144.0;
constexpr double TakeoffSpeed = 155.0;
constexpr double AirPitchThrust = 10.0;
constexpr double MaxAirSpin = 240.0 / DegreesPerRadian;
constexpr double LandingPitchTolerance = 40.0 / DegreesPerRadian;
constexpr double SpringStiffness = 162.0;
constexpr double SpringDamping = 20.0;
constexpr double SpringBump = 16.0;
constexpr double SpringDroop = 7.0;
constexpr double RideHeight = 5.0;
constexpr double ContactTolerance = 0.72;
constexpr double MaxFrameTime = 0.25;
constexpr double MaxStep = 1.0 / 240.0;
constexpr unsigned TimerIntervalMs = 16;
constexpr int DustLimit = 24;
constexpr double DustLifetime = 0.44;
constexpr double DustSpacing = 14.0;
constexpr double TrackSection = 780.0;
constexpr int CoinsPerSection = 4;
constexpr unsigned EnergyBit = 1u << CoinsPerSection;
constexpr int CoinPoints = 10;
constexpr int CheckpointPoints = 150;
constexpr int FlipPoints = 100;
constexpr double FlipNoticeSeconds = 1.9;
constexpr double FlipSeconds = 1.0;
constexpr double FlipLandingMargin = 0.14;
constexpr double FlipClearance = 7.0;
constexpr double OrdinaryAirDriveRatio = 0.35;
constexpr double CheckpointMeters = 250.0;
constexpr double CheckpointSpacing = CheckpointMeters * WorldUnitsPerMeter;
constexpr double EnergyCapacity = 100.0;
constexpr double CellEnergy = 30.0;
constexpr double NitroCapacity = 100.0;
constexpr double NitroCost = 45.0;
constexpr double NitroSeconds = 1.65;
constexpr double NitroRecharge = 16.0;
constexpr double NitroDrive = 255.0;
constexpr double NitroSpeed = 445.0;
constexpr double RocketSeconds = 2.25;
constexpr double RocketCooldownSeconds = 3.0;
constexpr double RocketWarmupSeconds = 0.10;
constexpr double RocketAscentSeconds = 0.48;
constexpr double MaxRocketUpSpeed = 240.0;
constexpr double RocketLiftAcceleration = 850.0;
constexpr double RocketThrustRate = 18000.0;
constexpr double RocketAirAcceleration = 500.0;
constexpr double RocketAirSpeedRatio = 0.97;
constexpr double RocketLandingRange = 72.0;
constexpr double RocketMaxLandingRange = 165.0;
constexpr double RocketLandingSpeed = 105.0;
constexpr int ExhaustLimit = 48;
constexpr double ExhaustInterval = 0.025;
constexpr double ExhaustLifetime = 0.32;
constexpr double BoulderSpacing = 4.0 * TrackSection;
constexpr double FirstBoulderX = StartingX + TrackSection + 88.0;
constexpr double BoulderMaxHalfWidth = 72.0;
constexpr int GiantBoulderIndex = -2;
constexpr double GiantBoulderX = 3820.0;
constexpr double GiantBoulderHalfWidth = 110.0;
constexpr double GiantBoulderHeight = 80.0;
constexpr double GiantSupplyX = 3430.0;
constexpr double CanyonLeft = 5350.0;
constexpr double CanyonRight = 5750.0;
constexpr double CanyonBankY = 180.0;
constexpr double CanyonFloorY = 20.0;
constexpr double CanyonWallWidth = 48.0;
constexpr double CanyonPlatform = 180.0;
constexpr double CanyonBlend = 220.0;
constexpr double CanyonJumpMarker = CanyonLeft - 135.0;
constexpr double CanyonSupplyX = 5160.0;
constexpr double HillApproachX = 7900.0;
constexpr double HillStartX = 8030.0;
constexpr double HillSummitX = 8590.0;
constexpr double HillPlateauEnd = 8820.0;
constexpr double HillDescentEnd = 9570.0;
constexpr double HillBaseY = 230.0;
constexpr double HillHeight = 270.0;
constexpr double HillSupplyX = 7920.0;
constexpr double BridgeLength = 560.0;
constexpr int BridgeSegments = 28;
constexpr double BridgeStep = BridgeLength / BridgeSegments;
constexpr double BridgeApproach = 120.0;
constexpr double BridgeWallWidth = 72.0;
constexpr double FirstBridgeBank = FirstGravityZone + GravityZoneLength + 150.0;
constexpr double BridgeRestore = 6.5;
constexpr double BridgeCoupling = 180.0;
constexpr double BridgeDamping = 4.8;
constexpr double BridgeMassRatio = 7.5;
constexpr double BridgeImpactRatio = 0.45;
constexpr double BridgeMaxSag = 36.0;
constexpr double BridgeMaxRise = 8.0;
constexpr int FlashLimit = 12;
constexpr double FlashSeconds = 0.62;
constexpr double RockContactRadius = 17.0;

struct Point {
    double x, y;
};

constexpr Point ThrusterNozzles[] = {{-27, -6}, {27, -6}};

struct Spring {
    double displacement = 0.0, velocity = 0.0;
};

struct BridgeLayout {
    int index = -1;
    double start = -1.0, leftY = 0.0, rightY = 0.0;
};

struct BridgeMotion {
    int index = -1;
    Spring deck[BridgeSegments + 1] = {};
};

struct WheelSurface {
    Point contact;
    double hubY, slope;
    bool onBoulder = false;
    int bridge = -1;
};

struct SuspensionWheel {
    Point center{};
    Spring spring;
    WheelSurface surface{};
    double roadSpeed = 0.0, impact = 0.0;
    bool contacting = false;
    double radius = WheelRadius;
};

struct ChassisPose {
    Point position;
    double pitch;
};

struct FlipProgress {
    int direction = -1;
    double elapsed = 0.0, startPitch = 0.0, startSpin = 0.0;
    int completed[2] = {};
};

struct FlipMotion {
    double pitch, spin;
};

struct FlipNotice {
    int count = 0;
    double remaining = 0.0;
};

constexpr Point FrontLamp = {102, 32};
constexpr Point RearLamp = {-103, 31};

struct Color {
    GLubyte red, green, blue, alpha = 255;
};

struct SceneLight {
    Color sky[6];
    Color glow, ridgeTint, roverTint;
    Point sun;
    double night, sunset, sunVisibility, lamps;
};

struct Rect {
    double left, bottom, right, top;
};

struct PedalInput {
    bool letter = false;
    bool arrow = false;
    bool mouse = false;
};

struct DustPuff {
    Point position;
    Point velocity;
    double life, strength;
};

struct ExhaustPuff {
    Point position, velocity;
    double life = 0.0;
};

enum class ObjectKind { Coin, Energy, Rock };
enum class Screen { Menu, Controls, Playing, Paused, GameOver };
enum class Action { Play, Controls, Menu, Pause, Exit, Rocket, Wheels, Frontflip, Backflip };
enum class ChallengeState { Upcoming, Active, Passed, Failed };

struct ChallengeDefinition {
    int id;
    const char* name;
    const char* objective;
    const char* controls;
    double startX, finishX, timeLimit;
    int reward;
    bool (*completed)(const ChallengeDefinition&);
};

struct ChallengeRun {
    ChallengeState state = ChallengeState::Upcoming;
    double elapsed = 0.0, notice = 0.0;
    const char* failureReason = nullptr;
    bool entered = false;
};

bool bridgeChallengeComplete(const ChallengeDefinition& challenge);

constexpr double ChallengePreviewDistance = 520.0;
constexpr double ChallengeNoticeSeconds = 3.6;
constexpr ChallengeDefinition Challenges[] = {
    {1, "SUSPENSION BRIDGE", "Cross and reach stable ground", "A / D DRIVE   W / J OPTIONAL",
     FirstBridgeBank - BridgeApproach, FirstBridgeBank + BridgeLength, 0.0, 250, bridgeChallengeComplete},
    {2, "GIANT BOULDER", "Clear the rock and land safely", "W EXPAND WHEELS  /  J BOOST",
     GiantBoulderX - GiantBoulderHalfWidth - 160.0, GiantBoulderX + GiantBoulderHalfWidth + 24.0,
     15.0, 250, bridgeChallengeComplete},
    {3, "CANYON JUMP", "Jump the gap to the far bank", "J BOOST + D   /   A TO STEER BACK",
     CanyonLeft - 245.0, CanyonRight, 0.0, 250, bridgeChallengeComplete},
    {4, "EXTREME HILL CLIMB", "Reach the summit on both wheels", "D DRIVE   SPACE NITRO   W / J",
     HillApproachX, HillSummitX, 20.0, 250, bridgeChallengeComplete}
};
constexpr int ChallengeCount = sizeof(Challenges) / sizeof(Challenges[0]);

struct TrackObject {
    double x;
    int section;
    unsigned bit;
    ObjectKind kind;
};

struct PickupFlash {
    Point origin;
    ObjectKind kind;
    double life;
    int amount;
};

struct Button {
    Screen screen;
    Action action;
    Rect bounds;
    const char* label;
    bool primary = false;
};

constexpr Color RoverIvory = {244, 234, 213};
constexpr Color RoverOrange = {239, 117, 53};
constexpr Color Ink = {24, 24, 36};
constexpr Color LightGold = {255, 210, 145};
constexpr Color CoinGold = {255, 197, 76};
constexpr Color EnergyMint = {119, 236, 188};
constexpr Color NitroBlue = {112, 199, 255};
constexpr Color GravityCyan = {123, 226, 249};
constexpr Color GravityViolet = {174, 131, 248};
constexpr Rect BrakePedal = {40, 25, 220, 115};
constexpr Rect AcceleratorPedal = {980, 25, 1160, 115};
constexpr Rect PauseIcon = {1114, 539, 1160, 583};
constexpr Rect RocketButton = {375, 30, 588, 103};
constexpr Rect WheelsButton = {612, 30, 825, 103};
constexpr Rect FrontflipButton = {234, 35, 362, 98};
constexpr Rect BackflipButton = {838, 35, 966, 98};

constexpr Button Buttons[] = {
    {Screen::Menu, Action::Play, {76, 303, 345, 357}, "PLAY", true},
    {Screen::Menu, Action::Controls, {76, 238, 345, 292}, "CONTROLS"},
    {Screen::Menu, Action::Exit, {76, 173, 345, 227}, "EXIT"},
    {Screen::Controls, Action::Menu, {473, 127, 727, 176}, "BACK", true},
    {Screen::Playing, Action::Pause, PauseIcon, nullptr},
    {Screen::Playing, Action::Rocket, RocketButton, "JUMP BOOSTER [J]"},
    {Screen::Playing, Action::Wheels, WheelsButton, "EXPAND WHEELS [W]"},
    {Screen::Playing, Action::Frontflip, FrontflipButton, "FRONTFLIP [G]"},
    {Screen::Playing, Action::Backflip, BackflipButton, "BACKFLIP [H]"},
    {Screen::Paused, Action::Pause, PauseIcon, nullptr},
    {Screen::Paused, Action::Pause, {455, 304, 745, 354}, "RESUME", true},
    {Screen::Paused, Action::Menu, {455, 234, 745, 284}, "MAIN MENU"},
    {Screen::GameOver, Action::Play, {365, 189, 589, 242}, "RESTART", true},
    {Screen::GameOver, Action::Menu, {611, 189, 835, 242}, "MAIN MENU"},
};

int windowWidth = DefaultWindowWidth;
int windowHeight = DefaultWindowHeight;
int framebufferWidth = 0;
int framebufferHeight = 0;
int viewportX = 0;
int viewportY = 0;
int viewportWidth = SceneWidth;
int viewportHeight = SceneHeight;
int lastUpdateMs = 0;
bool framePending = true;
bool multisampling = false;
GLfloat maxLineWidth = 1.0f;
id openGLView = nullptr;
void* objcMessage = nullptr;
SEL (*registerSelector)(const char*) = nullptr;
GLuint planetDisplay = 0;
SceneLight sceneLight = {};
constexpr Color Untinted = {255, 255, 255};
Color sceneTint = Untinted;

double roverX = StartingX;
double roverY = 0.0;
double roverSpeed = 0.0;
double roverPitch = 0.0;
double verticalSpeed = 0.0;
double angularSpeed = 0.0;
Point airBodyOffset = {0.0, RideHeight};
double airBodyPitchOffset = 0.0;
FlipProgress airFlips;
FlipNotice flipNotices[2];
bool crashed = false;
SuspensionWheel wheels[2];
ChassisPose chassis{};
Spring driverLean, driverBob;
double brakeGlow = 0.0;
bool grounded = true;
bool settling = false;
double wheelRotation = 0.0;
double wheelRadius = WheelRadius;
bool wheelsExpanded = false;
bool wheelRadiusBlocked = false;
double rocketTime = 0.0;
double rocketCooldown = 0.0;
double rocketThrust = 0.0;
bool rocketFlight = false;
bool jumpHeld = false, wheelsHeld = false;
bool flipHeld[2] = {};
ExhaustPuff exhaust[ExhaustLimit] = {};
int nextExhaust = 0;
double exhaustClock = 0.0;
double cameraX = 0.0;
double cameraY = 0.0;
double farthestDistance = 0.0;
double gravityNotice = 0.0;
bool inGravityZone = false;
PedalInput brakeInput;
PedalInput acceleratorInput;
DustPuff dust[DustLimit] = {};
int nextDust = 0;
double dustTravel = 0.0;
bool hardBrakeDust = false;
double energy = EnergyCapacity;
double nitro = NitroCapacity;
double boostTime = 0.0;
double arcadeTime = 0.0;
double colonyNotice = 0.0;
double bridgeNotice = 0.0;
int occupiedBridge = -1;
BridgeMotion bridgeMotion;
ChallengeRun challengeRuns[ChallengeCount];
int occupiedColony = -1;
int announcedColony = -1;
double checkpointNotice = 0.0;
double strandedTime = 0.0;
long long score = 0;
long long coinCount = 0;
int reachedCheckpoint = 0;
int touchingRock = -1;
bool spaceHeld = false;
std::map<int, unsigned> pendingPickups;
int clearedSections = 0;
PickupFlash pickupFlashes[FlashLimit] = {};
int nextFlash = 0;
Screen screen = Screen::Menu;
Point pointer = {-1, -1};
const Button* pressedButton = nullptr;
double menuTime = 0.0;
double screenAge = 0.0;
double bestDistance = 0.0;
long long bestScore = 0;

Color tintColor(Color color, Color tint) {
    return {GLubyte((color.red * tint.red + 127) / 255), GLubyte((color.green * tint.green + 127) / 255),
            GLubyte((color.blue * tint.blue + 127) / 255), color.alpha};
}

void setColor(Color color) {
    if (sceneTint.red != 255 || sceneTint.green != 255 || sceneTint.blue != 255) {
        color = tintColor(color, sceneTint);
    }
    glColor4ub(color.red, color.green, color.blue, color.alpha);
}

Color mixColor(Color a, Color b, double t) {
    return {GLubyte(a.red + (b.red - a.red) * t), GLubyte(a.green + (b.green - a.green) * t),
            GLubyte(a.blue + (b.blue - a.blue) * t), GLubyte(a.alpha + (b.alpha - a.alpha) * t)};
}

Color withOpacity(Color color, double opacity) {
    color.alpha = GLubyte(color.alpha * opacity);
    return color;
}

double smoothRange(double value, double start, double end) {
    const double t = std::clamp((value - start) / (end - start), 0.0, 1.0);
    return t * t * (3.0 - 2.0 * t);
}

void drawEllipse(Point center, double radiusX, double radiusY, Color middle, Color edge) {
    const double radius = std::max(radiusX, radiusY);
    const int segments = std::clamp(int(24 + 4.6 * std::sqrt(radius * viewportWidth / SceneWidth)), 24, 160);
    const double stepX = std::cos(FullTurn / segments), stepY = std::sin(FullTurn / segments);
    const auto rotate = [&](Point p) { return Point{p.x * stepX - p.y * stepY, p.x * stepY + p.y * stepX}; };
    const bool feather = !multisampling && middle.alpha == 255 && edge.alpha == 255;
    const double border = feather ? 0.9 * SceneWidth / viewportWidth : 0.0;
    const double innerX = std::max(radiusX - border, radiusX * 0.6);
    const double innerY = std::max(radiusY - border, radiusY * 0.6);
    glBegin(GL_TRIANGLE_FAN);
    setColor(middle);
    glVertex2d(center.x, center.y);
    setColor(edge);
    Point p = {1, 0};
    for (int i = 0; i <= segments; ++i, p = rotate(p)) {
        glVertex2d(center.x + innerX * p.x, center.y + innerY * p.y);
    }
    glEnd();
    if (feather) {
        const bool blending = glIsEnabled(GL_BLEND);
        glEnable(GL_BLEND);
        glBegin(GL_QUAD_STRIP);
        p = {1, 0};
        for (int i = 0; i <= segments; ++i, p = rotate(p)) {
            setColor(edge);
            glVertex2d(center.x + innerX * p.x, center.y + innerY * p.y);
            setColor({edge.red, edge.green, edge.blue, 0});
            glVertex2d(center.x + radiusX * p.x, center.y + radiusY * p.y);
        }
        glEnd();
        if (!blending) {
            glDisable(GL_BLEND);
        }
    }
}

void drawDisk(Point center, double radius, Color middle, Color edge) {
    drawEllipse(center, radius, radius, middle, edge);
}

void drawPolygon(Color color, std::initializer_list<Point> points) {
    setColor(color);
    glBegin(GL_POLYGON);
    for (const Point point : points) {
        glVertex2d(point.x, point.y);
    }
    glEnd();
}

void drawFacet(Color shade, Color light, std::initializer_list<Point> points) {
    double bottom = points.begin()->y, top = bottom;
    for (const Point point : points) {
        bottom = std::min(bottom, point.y);
        top = std::max(top, point.y);
    }
    glBegin(GL_TRIANGLE_FAN);
    for (const Point point : points) {
        setColor(mixColor(shade, light, (point.y - bottom) / std::max(1.0, top - bottom)));
        glVertex2d(point.x, point.y);
    }
    glEnd();
}

struct Curve {
    Point control, end;
};

void drawForm(Color color, Point center, Point start, std::initializer_list<Curve> curves) {
    setColor(color);
    glBegin(GL_TRIANGLE_FAN);
    glVertex2d(center.x, center.y);
    glVertex2d(start.x, start.y);
    for (const Curve& curve : curves) {
        for (int i = 1; i <= 12; ++i) {
            const double t = i / 12.0, u = 1.0 - t;
            glVertex2d(u * u * start.x + 2 * u * t * curve.control.x + t * t * curve.end.x,
                       u * u * start.y + 2 * u * t * curve.control.y + t * t * curve.end.y);
        }
        start = curve.end;
    }
    glEnd();
}

void drawBeam(Point a, Point b, double width, Color color) {
    const double size = width / (2.0 * std::hypot(b.x - a.x, b.y - a.y));
    const double dx = (b.y - a.y) * size;
    const double dy = (a.x - b.x) * size;
    drawPolygon(color, {{a.x - dx, a.y - dy}, {a.x + dx, a.y + dy},
                        {b.x + dx, b.y + dy}, {b.x - dx, b.y - dy}});
}

void drawRect(Rect bounds, Color color) {
    drawPolygon(color, {{bounds.left, bounds.bottom}, {bounds.right, bounds.bottom},
                        {bounds.right, bounds.top}, {bounds.left, bounds.top}});
}

void drawMetal(Rect bounds, Color bottom, Color top) {
    glBegin(GL_QUADS);
    setColor(bottom);
    glVertex2d(bounds.left, bounds.bottom);
    glVertex2d(bounds.right, bounds.bottom);
    setColor(top);
    glVertex2d(bounds.right, bounds.top);
    glVertex2d(bounds.left, bounds.top);
    glEnd();
}

void drawPlate(Rect bounds, double radius, Color bottom, Color top) {
    const Point centers[] = {{bounds.right - radius, bounds.bottom + radius},
                             {bounds.right - radius, bounds.top - radius},
                             {bounds.left + radius, bounds.top - radius},
                             {bounds.left + radius, bounds.bottom + radius}};
    glBegin(GL_TRIANGLE_FAN);
    setColor(mixColor(bottom, top, 0.5));
    glVertex2d((bounds.left + bounds.right) / 2, (bounds.bottom + bounds.top) / 2);
    for (int corner = 0; corner < 4; ++corner) {
        for (int i = 0; i <= 12; ++i) {
            const double angle = (corner - 1 + i / 12.0) * FullTurn / 4;
            const double y = centers[corner].y + radius * std::sin(angle);
            setColor(mixColor(bottom, top, std::clamp((y - bounds.bottom) / (bounds.top - bounds.bottom), 0.0, 1.0)));
            glVertex2d(centers[corner].x + radius * std::cos(angle), y);
        }
    }
    setColor(bottom);
    glVertex2d(centers[0].x, bounds.bottom);
    glEnd();
}

void drawTint(Rect bounds, Color color) {
    glEnable(GL_BLEND);
    drawRect(bounds, color);
    glDisable(GL_BLEND);
}

void drawText(Point anchor, const char* text, double height, Color color, bool centered = false) {
    const auto* glyph = reinterpret_cast<const unsigned char*>(text);
    const double scale = height / 100.0;
    if (centered) {
        anchor.x -= glutStrokeLength(GLUT_STROKE_ROMAN, glyph) * scale / 2.0;
    }
    const float weight = std::clamp(float(height * 0.083 * viewportWidth / SceneWidth), 1.0f, maxLineWidth);
    glEnable(GL_BLEND);
    glLineWidth(weight);
    setColor(color);
    glPushMatrix();
    glTranslated(anchor.x, anchor.y, 0);
    glScaled(scale, scale, 1);
    for (; *glyph; ++glyph) {
        glutStrokeCharacter(GLUT_STROKE_ROMAN, *glyph);
    }
    glPopMatrix();
    glLineWidth(1.0f);
    glDisable(GL_BLEND);
}

void enableRetinaSurface() {
    objcMessage = dlsym(RTLD_DEFAULT, "objc_msgSend");
    registerSelector = reinterpret_cast<SEL (*)(const char*)>(dlsym(RTLD_DEFAULT, "sel_registerName"));
    const auto getClass = reinterpret_cast<id (*)(const char*)>(dlsym(RTLD_DEFAULT, "objc_getClass"));
    if (!objcMessage || !registerSelector || !getClass) {
        return;
    }
    const auto get = reinterpret_cast<id (*)(id, SEL)>(objcMessage);
    const id context = get(getClass("NSOpenGLContext"), registerSelector("currentContext"));
    openGLView = get(context, registerSelector("view"));
    if (openGLView) {
        const auto setFlag = reinterpret_cast<void (*)(id, SEL, BOOL)>(objcMessage);
        setFlag(openGLView, registerSelector("setWantsBestResolutionOpenGLSurface:"), YES);
        reinterpret_cast<void (*)(id, SEL)>(objcMessage)(context, registerSelector("update"));
    }
}

// ANM-061
void updateViewport() {
    Point pixels = {double(windowWidth), double(windowHeight)};
    if (openGLView) {
        const auto convert = reinterpret_cast<Point (*)(id, SEL, Point)>(objcMessage);
        pixels = convert(openGLView, registerSelector("convertSizeToBacking:"), pixels);
    }
    const int width = std::max(1, int(std::lround(pixels.x)));
    const int height = std::max(1, int(std::lround(pixels.y)));
    framebufferWidth = width;
    framebufferHeight = height;
    const double scale = std::min(double(width) / SceneWidth, double(height) / SceneHeight);
    viewportWidth = std::max(1, int(std::lround(SceneWidth * scale)));
    viewportHeight = std::max(1, int(std::lround(SceneHeight * scale)));
    viewportX = (width - viewportWidth) / 2;
    viewportY = (height - viewportHeight) / 2;

    glViewport(viewportX, viewportY, viewportWidth, viewportHeight);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0.0, SceneWidth, 0.0, SceneHeight, -1.0, 1.0);
    glMatrixMode(GL_MODELVIEW);
}

// ANM-062
void reshape(int width, int height) {
    windowWidth = std::max(width, 1);
    windowHeight = std::max(height, 1);
    updateViewport();
    framePending = true;
    glutPostRedisplay();
}

// ANM-063
Point screenToLogical(int x, int y) {
    const double pixelX = double(x) * framebufferWidth / windowWidth;
    const double pixelY = (double(windowHeight) - y) * framebufferHeight / windowHeight;
    return {(pixelX - viewportX) * SceneWidth / viewportWidth,
            (pixelY - viewportY) * SceneHeight / viewportHeight};
}

bool pedalHeld(const PedalInput& input) {
    return input.letter || input.arrow || input.mouse;
}

// ANM-075
void clearInput() {
    brakeInput = {};
    acceleratorInput = {};
    spaceHeld = false;
    jumpHeld = wheelsHeld = false;
    flipHeld[0] = flipHeld[1] = false;
    pressedButton = nullptr;
}

// ANM-076
void showScreen(Screen next) {
    clearInput();
    screen = next;
    screenAge = 0.0;
    lastUpdateMs = glutGet(GLUT_ELAPSED_TIME);
    framePending = true;
}

double runDistance() {
    return (roverX - StartingX) / WorldUnitsPerMeter;
}

bool contains(Rect bounds, Point point) {
    return point.x >= bounds.left && point.x <= bounds.right &&
           point.y >= bounds.bottom && point.y <= bounds.top;
}

double gravityZoneStrength(double worldX);
void emitDust(const WheelSurface& surface, double scatter, double lift, double strength, double duration = 1.0);
void updateDust(double dt, double travel, double acceleration, double drive, double braking);
void updateArcade(double dt, double drive, double oldX);
void updateCamera(double dt);
void updateExhaust(double dt, double intensity);
void endRun(const char* reason);
void endRun(const char* reason);

#include "environment.cpp"
#include "physics.cpp"
#include "character.cpp"
#include "TIMER.cpp"

// ANM-077
void resetGame() {
    roverX = StartingX;
    roverSpeed = roverPitch = wheelRotation = cameraX = cameraY = 0.0;
    verticalSpeed = angularSpeed = 0.0;
    airBodyOffset = {0.0, RideHeight};
    airBodyPitchOffset = 0.0;
    airFlips = {};
    for (FlipNotice& notice : flipNotices) {
        notice = {};
    }
    crashed = false;
    wheelRadius = WheelRadius;
    wheelsExpanded = false;
    wheelRadiusBlocked = false;
    rocketTime = rocketCooldown = rocketThrust = exhaustClock = 0.0;
    rocketFlight = false;
    nextExhaust = 0;
    for (ExhaustPuff& puff : exhaust) {
        puff = {};
    }
    farthestDistance = gravityNotice = 0.0;
    grounded = true;
    settling = inGravityZone = false;
    for (DustPuff& puff : dust) {
        puff.life = 0.0;
    }
    dustTravel = 0.0;
    hardBrakeDust = false;
    nextDust = 0;
    pendingPickups.clear();
    clearedSections = 0;
    for (PickupFlash& flash : pickupFlashes) {
        flash.life = 0.0;
    }
    nextFlash = 0;
    energy = EnergyCapacity;
    nitro = NitroCapacity;
    boostTime = arcadeTime = checkpointNotice = colonyNotice = strandedTime = 0.0;
    score = coinCount = 0;
    reachedCheckpoint = 0;
    touchingRock = occupiedColony = announcedColony = -1;
    bridgeMotion = {};
    bridgeNotice = 0.0;
    occupiedBridge = -1;
    for (auto& challenge : challengeRuns) challenge = {};
    resetSuspension();
    showScreen(Screen::Playing);
}

// ANM-064
const Button* buttonAt(Point point) {
    for (const Button& button : Buttons) {
        if (button.screen == screen && contains(button.bounds, point)) {
            return &button;
        }
    }
    return nullptr;
}

// ANM-074
void activate(Action action) {
    switch (action) {
        case Action::Play: resetGame(); break;
        case Action::Controls: showScreen(Screen::Controls); break;
        case Action::Menu: showScreen(Screen::Menu); break;
        case Action::Pause:
            showScreen(screen == Screen::Playing ? Screen::Paused : Screen::Playing);
            break;
        case Action::Exit: std::exit(0);
        case Action::Rocket: startRocket(); break;
        case Action::Wheels: toggleWheels(); break;
        case Action::Frontflip: startFlip(0); break;
        case Action::Backflip: startFlip(1); break;
    }
}

// ANM-065
void pointerMoved(int x, int y) {
    pointer = screenToLogical(x, y);
}

// ANM-066
void pointerEntry(int state) {
    if (state == GLUT_LEFT) {
        pointer = {-1, -1};
    }
}

// ANM-067
void mouseButton(int button, int state, int x, int y) {
    pointerMoved(x, y);
    if (button != GLUT_LEFT_BUTTON) {
        return;
    }
    const Button* hovered = buttonAt(pointer);
    if (screen == Screen::Playing) {
        brakeInput.mouse = state == GLUT_DOWN && contains(BrakePedal, pointer);
        acceleratorInput.mouse = state == GLUT_DOWN && contains(AcceleratorPedal, pointer);
    }
    if (state == GLUT_DOWN) {
        pressedButton = hovered;
    } else {
        const Button* clicked = pressedButton;
        pressedButton = nullptr;
        if (clicked && clicked == hovered) {
            activate(clicked->action);
        }
    }
}

// ANM-068
void setLetter(unsigned char key, bool pressed) {
    if (key == 'a' || key == 'A') {
        brakeInput.letter = pressed;
    } else if (key == 'd' || key == 'D') {
        acceleratorInput.letter = pressed;
    }
}

// ANM-069
void keyDown(unsigned char key, int, int) {
    const bool inRun = screen == Screen::Playing || screen == Screen::Paused;
    if (inRun && (key == 'p' || key == 'P' || key == 27)) {
        activate(Action::Pause);
    } else if (key == 27 && (screen == Screen::Controls || screen == Screen::GameOver)) {
        activate(Action::Menu);
    } else if (screen == Screen::Menu && (key == 'c' || key == 'C')) {
        activate(Action::Controls);
    } else if ((key == '\r' || key == '\n') && (screen == Screen::Menu || screen == Screen::GameOver)) {
        resetGame();
    } else if ((key == 'r' || key == 'R') && (inRun || screen == Screen::GameOver)) {
        resetGame();
    } else if (screen == Screen::Playing) {
        if (key == ' ') {
            if (!spaceHeld) {
                startNitro();
            }
            spaceHeld = true;
        } else if (key == 'j' || key == 'J') {
            if (!jumpHeld) {
                startRocket();
            }
            jumpHeld = true;
        } else if (key == 'w' || key == 'W') {
            if (!wheelsHeld) {
                toggleWheels();
            }
            wheelsHeld = true;
        } else if (key == 'g' || key == 'G' || key == 'h' || key == 'H') {
            const int direction = key == 'g' || key == 'G' ? 0 : 1;
            if (!flipHeld[direction]) startFlip(direction);
            flipHeld[direction] = true;
        } else {
            setLetter(key, true);
        }
    }
}

// ANM-070
void keyUp(unsigned char key, int, int) {
    if (key == ' ') {
        spaceHeld = false;
    } else if (key == 'j' || key == 'J') {
        jumpHeld = false;
    } else if (key == 'w' || key == 'W') {
        wheelsHeld = false;
    } else if (key == 'g' || key == 'G' || key == 'h' || key == 'H') {
        flipHeld[key == 'g' || key == 'G' ? 0 : 1] = false;
    } else {
        setLetter(key, false);
    }
}

// ANM-071
void setArrow(int key, bool pressed) {
    if (key == GLUT_KEY_LEFT) {
        brakeInput.arrow = pressed;
    } else if (key == GLUT_KEY_RIGHT) {
        acceleratorInput.arrow = pressed;
    }
}

// ANM-072
void arrowDown(int key, int, int) {
    if (screen == Screen::Playing) {
        setArrow(key, true);
    }
}

// ANM-073
void arrowUp(int key, int, int) {
    setArrow(key, false);
}

// ANM-078
void visibilityChanged(int state) {
    if (state == GLUT_NOT_VISIBLE) {
        clearInput();
        pointer = {-1, -1};
        if (screen == Screen::Playing) {
            boostTime = 0.0;
        }
    }
}

// ANM-029
void drawScene(double viewX) {
    drawSky(arcadeTime);
    glPushMatrix();
    glTranslated(0, -cameraY * 0.16, 0);
    drawMarsBackground(viewX);
    glPopMatrix();

    glPushMatrix();
    glTranslated(-viewX, -cameraY, 0);
    drawColonies(viewX);
    drawDust();
    drawNitroTrail();
    drawExhaust();
    drawTerrain(viewX);
    drawBridges(viewX);
    drawBoulders(viewX);
    drawSurvivalChallenges(viewX);
    drawGravityZones(viewX);
    drawContactShadow(roverX, grounded ? 0.0 : std::max(0.0, roverY - wheelSupport(roverX, roverPitch)));
    drawHeadlights(chassis.position, chassis.pitch);
    drawTrackObjects(viewX);
    const Point fabric = {std::clamp(-driverLean.velocity * 0.06, -1.3, 1.3),
                          std::clamp(-driverBob.velocity * 0.08, -1.5, 1.5)};
    drawRover(chassis, wheels, wheelRotation, {driverLean.displacement, driverBob.displacement}, fabric, brakeGlow,
              rocketIntensity());
    drawPickupFlashes();
    glPopMatrix();
}

// ANM-059
void drawMenuScene() {
    constexpr double zoom = 1.7;
    const double viewX = 108.0 + 78.0 * std::sin(menuTime * 0.23);
    const double previewX = viewX + (851.0 + 12.0 * std::sin(menuTime * 0.51)) / zoom;
    double pitch = 0.0;
    const double axle = axleHeight(previewX, pitch, WheelRadius);
    const double rotation = -std::remainder(previewX / WheelRadius, FullTurn);
    SuspensionWheel preview[2];
    for (int i = 0; i < 2; ++i) {
        const double side = i == 0 ? -1.0 : 1.0;
        preview[i].center = {previewX + side * HalfAxle * std::cos(pitch), axle + side * HalfAxle * std::sin(pitch)};
    }
    drawSky(menuTime);
    drawMarsBackground(viewX * 2.2);
    glPushMatrix();
    glScaled(zoom, zoom, 1);
    glTranslated(-viewX, -145.0, 0);
    drawTerrain(viewX);
    drawContactShadow(previewX, 0.0, WheelRadius);
    drawRover({{previewX, axle + RideHeight}, pitch}, preview, rotation);
    glPopMatrix();
}

// OBJ-069, ANM-060
void display() {
    if (!framePending) {
        return;
    }
    framePending = false;
    updateViewport();
    glClear(GL_COLOR_BUFFER_BIT);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    if (screen == Screen::Menu || screen == Screen::Controls) {
        sceneLight = sampleLighting(10 + 3 * std::sin(menuTime * 0.19));
        drawMenuScene();
    } else {
        sceneLight = sampleLighting(arcadeTime);
        drawScene(cameraX);
        drawHud();
    }
    switch (screen) {
        case Screen::Menu: drawMainMenu(); break;
        case Screen::Controls: drawControls(); break;
        case Screen::Paused: drawPauseScreen(); break;
        case Screen::GameOver: drawGameOver(); break;
        case Screen::Playing: break;
    }
    for (const Button& button : Buttons) {
        if (button.screen == screen && button.action != Action::Rocket && button.action != Action::Wheels &&
            button.action != Action::Frontflip && button.action != Action::Backflip) {
            drawButton(button);
        }
    }
    constexpr double fadeTime = 0.20;
    if (screenAge < fadeTime) {
        drawTint({0, 0, SceneWidth, SceneHeight}, {16, 11, 25, GLubyte(85 * (1 - screenAge / fadeTime))});
    }
    glutSwapBuffers();
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    constexpr unsigned baseMode = GLUT_DOUBLE | GLUT_RGB;
    glutInitDisplayMode(baseMode | GLUT_MULTISAMPLE);
    if (!glutGet(GLUT_DISPLAY_MODE_POSSIBLE)) {
        glutInitDisplayMode(baseMode);
    }
    glutInitWindowSize(DefaultWindowWidth, DefaultWindowHeight);
    glutCreateWindow("MARS: Rover Climb");
    enableRetinaSurface();
    reshape(glutGet(GLUT_WINDOW_WIDTH), glutGet(GLUT_WINDOW_HEIGHT));
    if (CGLContextObj context = CGLGetCurrentContext()) {
        const GLint interval = 1;
        CGLSetParameter(context, kCGLCPSwapInterval, &interval);
    }

    glClearColor(0.035f, 0.027f, 0.046f, 1.0f);
    glDisable(GL_DEPTH_TEST);
    glShadeModel(GL_SMOOTH);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    GLint sampleBuffers = 0, samples = 0;
    glGetIntegerv(GL_SAMPLE_BUFFERS, &sampleBuffers);
    glGetIntegerv(GL_SAMPLES, &samples);
    multisampling = sampleBuffers > 0 && samples > 1;
    if (multisampling) {
        glEnable(GL_MULTISAMPLE);
    } else {
        glEnable(GL_LINE_SMOOTH);
        glHint(GL_LINE_SMOOTH_HINT, GL_NICEST);
    }
    GLfloat lineRange[2] = {1, 1};
    glGetFloatv(multisampling ? GL_ALIASED_LINE_WIDTH_RANGE : GL_SMOOTH_LINE_WIDTH_RANGE, lineRange);
    maxLineWidth = std::max(1.0f, lineRange[1]);
    planetDisplay = glGenLists(1);
    if (planetDisplay != 0) {
        glNewList(planetDisplay, GL_COMPILE);
        drawDistantPlanets();
        glEndList();
    }

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutMouseFunc(mouseButton);
    glutPassiveMotionFunc(pointerMoved);
    glutMotionFunc(pointerMoved);
    glutEntryFunc(pointerEntry);
    glutKeyboardFunc(keyDown);
    glutKeyboardUpFunc(keyUp);
    glutSpecialFunc(arrowDown);
    glutSpecialUpFunc(arrowUp);
    glutVisibilityFunc(visibilityChanged);
    glutIgnoreKeyRepeat(1);

    showScreen(Screen::Menu);
    glutTimerFunc(TimerIntervalMs, tick, 0);
    glutMainLoop();
    return 0;
}

/*

cd "/Users/dipro/Desktop/Quantum_Code/All Projects/OpenGL/CG_Project" &&
clang++ -std=c++17 -Wno-deprecated-declarations main.cpp -framework OpenGL -framework GLUT -o /tmp/mars_rover &&
/tmp/mars_rover

*/
