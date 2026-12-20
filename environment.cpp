#include <cstdio>

struct SoilLayer {
    double depth, ripple;
    Color color;
};

namespace Mars {
constexpr double SolSeconds = 120.0;
constexpr Color DustCore = {249, 167, 101};
constexpr Color DustEdge = {218, 106, 83, 0};
constexpr Color DustGrain = {254, 182, 109};
constexpr double SkyHeights[] = {0, 270, 365, 460, 560, SceneHeight};
constexpr Point RingedPlanet = {974, 493};
constexpr double RingedPlanetRadius = 91;
struct SkyPhase {
    double time;
    Color sky[6];
    Color glow, ridgeTint, roverTint;
    double night, sunset;
};
constexpr SkyPhase Sunrise = {0, {{223, 109, 79}, {217, 104, 89}, {149, 63, 112},
                                  {84, 48, 106}, {46, 34, 88}, {25, 25, 65}},
                             {255, 157, 107}, {243, 206, 247}, {255, 224, 228}, 0.30, 0.12};
constexpr SkyPhase Day = {30, {{239, 124, 68}, {219, 106, 67}, {180, 83, 86},
                               {116, 64, 91}, {67, 51, 86}, {39, 36, 68}},
                          {255, 179, 106}, {255, 255, 255}, {255, 255, 255}, 0.0, 0.0};
constexpr SkyPhase Sunset = {59, {{216, 76, 62}, {209, 78, 62}, {167, 53, 89},
                                  {93, 36, 104}, {56, 32, 91}, {33, 24, 68}},
                             {255, 119, 80}, {253, 180, 209}, {255, 215, 224}, 0.26, 0.82};
constexpr SkyPhase Night = {89, {{38, 32, 64}, {48, 41, 83}, {40, 34, 84},
                                 {29, 28, 73}, {21, 22, 58}, {12, 17, 40}},
                            {115, 134, 231}, {164, 181, 255}, {155, 178, 231}, 1.0, 0.0};
constexpr SkyPhase LateNight = [] { auto phase = Night; phase.time = 106; return phase; }();
constexpr SkyPhase SkyCycle[] = {Sunrise, Day, Sunset, Night, LateNight};
constexpr Color RidgeTop[] = {{150, 76, 96}, {117, 52, 77}, {83, 37, 65}};
constexpr Color RidgeBase[] = {{216, 120, 91}, {172, 75, 72}, {132, 56, 59}};
constexpr SoilLayer Soil[] = {{675, 0, {76, 29, 44}}, {95, 9, {127, 49, 49}},
                              {81, 10, {156, 58, 50}}, {71, 8, {143, 50, 48}},
                              {53, 8, {170, 67, 47}}, {43, 7, {162, 61, 43}},
                              {27, 4, {191, 81, 48}}, {16, 4, {209, 89, 47}},
                              {3, 0, {226, 108, 51}}, {0, 0, {255, 164, 82}}};
constexpr double FirstColony = 875.0;
constexpr double ColonySpacing = 3360.0;
constexpr double ColonyRadius = 285.0;
constexpr const char* ColonyNames[] = {"ARES RESEARCH STATION", "SECTOR 07 - ABANDONED",
                                       "OLYMPUS OUTPOST", "LOST COLONY 09"};
}

// ANM-030
SceneLight sampleLighting(double time) {
    const double phase = std::fmod(time, Mars::SolSeconds);
    const auto* current = Mars::SkyCycle;
    const auto* last = Mars::SkyCycle + sizeof(Mars::SkyCycle) / sizeof(*current) - 1;
    while (current != last && phase >= (current + 1)->time) {
        ++current;
    }
    const auto& next = current == last ? Mars::Sunrise : current[1];
    const double blend = smoothRange(phase, current->time, current == last ? Mars::SolSeconds : next.time);
    SceneLight light = {};
    for (int i = 0; i < 6; ++i) {
        light.sky[i] = mixColor(current->sky[i], next.sky[i], blend);
    }
    light.glow = mixColor(current->glow, next.glow, blend);
    light.ridgeTint = mixColor(current->ridgeTint, next.ridgeTint, blend);
    light.roverTint = mixColor(current->roverTint, next.roverTint, blend);
    light.night = current->night + (next.night - current->night) * blend;
    light.sunset = current->sunset + (next.sunset - current->sunset) * blend;
    const double orbit = FullTurn * (phase / Mars::SolSeconds + 0.012);
    light.sun = {538 - 353 * std::cos(orbit), 350 + 199 * std::sin(orbit)};
    light.sunVisibility = smoothRange(light.sun.y, 331, 409);
    light.lamps = smoothRange(light.night, 0.19, 0.78);
    return light;
}

// OBJ-004
void drawPlanetRing(bool front) {
    constexpr double radii[] = {103, 111, 128, 134, 148};
    constexpr int opacity[] = {0, 81, 55, 111, 0};
    for (int band = 0; band < 4; ++band) {
        glBegin(GL_QUAD_STRIP);
        for (int i = 0; i <= 96; ++i) {
            const double angle = FullTurn * (i / 192.0 + (front ? 0.5 : 0.0));
            for (int edge = band; edge <= band + 1; ++edge) {
                setColor({255, 190, 144, GLubyte(opacity[edge])});
                glVertex2d(radii[edge] * std::cos(angle), radii[edge] * 0.26 * std::sin(angle));
            }
        }
        glEnd();
    }
}

// OBJ-004, OBJ-005
void drawPlanet(Point center, double radius, Color shade, Color lit, bool rings) {
    glEnable(GL_BLEND);
    drawEllipse(center, radius * 1.65, radius * 1.52, {lit.red, lit.green, lit.blue, 51},
                {lit.red, lit.green, lit.blue, 0});
    glPushMatrix();
    glTranslated(center.x, center.y, 0);
    glRotated(-18, 0, 0, 1);
    glScaled(radius / 86.0, radius / 86.0, 1);
    if (rings) {
        drawPlanetRing(false);
    }
    glDisable(GL_BLEND);

    constexpr int rows = 56, columns = 64;
    for (int row = 0; row < rows; ++row) {
        glBegin(GL_QUAD_STRIP);
        for (int column = 0; column <= columns; ++column) {
            for (int edge = row; edge <= row + 1; ++edge) {
                const double latitude = (edge / double(rows) - 0.5) * FullTurn / 2;
                const double longitude = (column / double(columns) - 0.5) * FullTurn / 2;
                const double y = std::sin(latitude);
                const double x = std::cos(latitude) * std::sin(longitude);
                const double z = std::cos(latitude) * std::cos(longitude);
                const double bands = rings ? 0.062 * std::sin(y * 33 + 2 * std::sin(x * 2))
                                               + 0.024 * std::sin(y * 69 + 3 * x)
                                           : 0.095 * std::sin(5 * x + 4 * z) * std::cos(10 * y - 3 * x);
                const double light = 0.29 - 0.43 * x + 0.58 * y + 0.39 * z + bands;
                const double rim = 0.10 * (1 - z) * std::max(0.0, y - x);
                setColor(mixColor(shade, lit, std::clamp(light + rim, 0.0, 1.0)));
                glVertex2d(86.0 * x, 86.0 * y);
            }
        }
        glEnd();
    }
    if (rings) {
        glEnable(GL_BLEND);
        drawPlanetRing(true);
        glDisable(GL_BLEND);
    }
    glPopMatrix();
}

// OBJ-004, OBJ-005
void drawDistantPlanets() {
    drawPlanet(Mars::RingedPlanet, Mars::RingedPlanetRadius, {52, 38, 76}, {226, 188, 176}, true);
    drawPlanet({814, 566}, 19, {65, 56, 94}, {198, 183, 211}, false);
}

// OBJ-001, OBJ-002, OBJ-003, OBJ-004, OBJ-006, ANM-031
void drawSky(double time) {
    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i < 6; ++i) {
        setColor(sceneLight.sky[i]);
        glVertex2d(0, Mars::SkyHeights[i]);
        glVertex2d(SceneWidth, Mars::SkyHeights[i]);
    }
    glEnd();

    const auto& light = sceneLight;
    const Color clearGlow = withOpacity(light.glow, 0);
    const Point sun = light.sun;
    glEnable(GL_BLEND);
    drawEllipse({sun.x, 357}, 730, 145, withOpacity(light.glow, 0.50 - light.night * 0.34), clearGlow);
    drawEllipse({sun.x * 0.75 + 95, 364}, 533, 49, withOpacity(light.glow, 0.25 - light.night * 0.13), clearGlow);
    drawEllipse({644, 404}, 462, 18, withOpacity(light.glow, 0.17 - light.night * 0.10), clearGlow);
    drawEllipse({1015, 432}, 330, 20, withOpacity(light.glow, 0.16 - light.night * 0.09), clearGlow);

    glPushMatrix();
    glTranslated(544, 570, 0);
    glRotated(12, 0, 0, 1);
    drawEllipse({0, 0}, 633, 100, withOpacity({96, 113, 217}, 0.27 * light.night), {96, 113, 217, 0});
    drawEllipse({-102, 12}, 384, 42, withOpacity({151, 117, 207}, 0.18 * light.night), {151, 117, 207, 0});
    drawEllipse({75, 32}, 477, 29, withOpacity({126, 153, 223}, 0.10 * light.night), {126, 153, 223, 0});
    glPopMatrix();

    for (unsigned i = 1; i <= 120; ++i) {
        const unsigned seed = i * 2654435761u;
        const double x = double(seed % SceneWidth);
        const Point star = {x, (i % 3 == 0 ? 517.0 + x * 0.116 : 424.0) + double((seed >> 18) % (i % 3 == 0 ? 68 : 245))};
        const bool bright = i % 17 == 0;
        const double twinkle = 0.82 + 0.18 * std::sin(time * (0.8 + (seed % 7) * 0.21) + i * 3.1);
        const double opacity = (0.12 + 0.88 * light.night) * twinkle;
        const Color starColor = i % 4 == 0 ? Color{255, 220, 195} : Color{204, 224, 255};
        const Color clear = withOpacity(starColor, 0);
        drawDisk(star, bright ? 2.5 : 1.46, withOpacity(starColor, opacity * (bright ? 1.0 : 0.72)), clear);
        if (bright) {
            const Color ray = withOpacity(starColor, opacity * 0.56);
            drawEllipse(star, 5.2, 0.84, ray, clear);
            drawEllipse(star, 0.84, 4.2, ray, clear);
        }
    }
    if (light.sunVisibility > 0.0) {
        const double visibility = light.sunVisibility;
        const Color core = mixColor({255, 247, 185}, {255, 179, 116}, light.sunset);
        drawEllipse(sun, 253, 178, withOpacity(light.glow, visibility * 0.54), clearGlow);
        drawDisk(sun, 65, withOpacity(core, visibility * 0.72), withOpacity(core, 0));
        drawDisk(sun, 22.5, withOpacity(core, visibility), withOpacity(light.glow, visibility * 0.95));
    }
    glDisable(GL_BLEND);
    if (planetDisplay != 0) {
        glCallList(planetDisplay);
    } else {
        drawDistantPlanets();
    }
    glEnable(GL_BLEND);
    drawDisk(Mars::RingedPlanet, Mars::RingedPlanetRadius, withOpacity({42, 63, 125}, light.night * 0.34),
             withOpacity({60, 81, 150}, light.night * 0.18));
    drawDisk({1095, 549}, 7, withOpacity({173, 205, 243}, light.night * 0.75),
             withOpacity({95, 110, 171}, light.night * 0.48));
    glDisable(GL_BLEND);
}

// OBJ-007, ANM-033
void drawMountainRange(std::initializer_list<Point> ridge, double scroll, Color crest, Color base) {
    const double period = (ridge.end() - 1)->x;
    const double offset = scroll - period * std::floor(scroll / period);
    for (int band = 0; band < 3; ++band) {
        if (band == 1) {
            glEnable(GL_BLEND);
        }
        glBegin(GL_QUAD_STRIP);
        for (double left = -offset; left < SceneWidth; left += period) {
            for (const Point* peak = ridge.begin(); peak + 1 != ridge.end(); ++peak) {
                const Point next = peak[1];
                for (int i = 0; i <= 6; ++i) {
                    const double t = i / 6.0;
                    const double x = peak->x + (next.x - peak->x) * t;
                    const double roughness = 4 * t * (1 - t) * (2.9 * std::sin(x * 0.22) + 1.45 * std::sin(x * 0.58));
                    const double height = peak->y + (next.y - peak->y) * t + roughness;
                    const double seams = 5.0 * std::sin(FullTurn * x / period * 11.0);
                    if (band == 0) {
                        setColor(base);
                        glVertex2d(left + x, 0);
                        setColor(mixColor(crest, base, 0.12 + 0.10 * std::sin(FullTurn * x / period * 3)));
                        glVertex2d(left + x, height);
                    } else {
                        const double depth = band == 1 ? 16.0 : 43.0;
                        setColor({49, 24, 51, 0});
                        glVertex2d(left + x, height - depth - 13.0 + seams);
                        setColor(band == 1 ? Color{248, 166, 127, 32} : Color{67, 28, 58, 39});
                        glVertex2d(left + x, height - depth + seams);
                    }
                }
            }
        }
        glEnd();
    }

    glBegin(GL_TRIANGLES);
    for (double left = -offset; left < SceneWidth; left += period) {
        for (const Point* peak = ridge.begin(); peak + 1 != ridge.end(); ++peak) {
            const Point& next = peak[1];
            if (peak->y - next.y > 10) {
                const double x = left + peak->x;
                const double width = next.x - peak->x;
                setColor({50, 20, 49, 87});
                glVertex2d(x, peak->y);
                setColor({50, 18, 42, 39});
                glVertex2d(x + width, next.y);
                setColor({59, 22, 51, 0});
                glVertex2d(x + width * 0.64, next.y - 82.0);
            }
        }
    }
    glEnd();
    glDisable(GL_BLEND);
}

// OBJ-008
void drawCrater(Point center, double radius, double depth) {
    drawEllipse(center, radius * 1.04, depth * 1.10, {120, 56, 65}, {83, 36, 58});
    drawEllipse({center.x - radius * 0.03, center.y + depth * 0.14}, radius * 0.87, depth * 0.70,
                {114, 45, 54}, {55, 25, 47});

    constexpr double rim[] = {0.79, 0.89, 0.95, 1.08};
    constexpr int opacity[] = {0, 139, 139, 0};
    glEnable(GL_BLEND);
    for (int band = 0; band < 3; ++band) {
        glBegin(GL_QUAD_STRIP);
        for (int i = 0; i <= 64; ++i) {
            const double angle = FullTurn * i / 64;
            const double cosine = std::cos(angle), sine = std::sin(angle);
            const double rocks = std::sin(3 * angle + depth) * 0.043 + std::sin(7 * angle) * 0.020;
            const Color rock = mixColor({102, 48, 62}, {234, 128, 75}, 0.50 - sine * 0.41 - cosine * 0.08);
            for (int edge = band; edge <= band + 1; ++edge) {
                setColor({rock.red, rock.green, rock.blue, GLubyte(opacity[edge])});
                glVertex2d(center.x + radius * cosine * (rim[edge] + rocks),
                           center.y + depth * sine * (rim[edge] + rocks));
            }
        }
        glEnd();
    }
    glDisable(GL_BLEND);
}

// OBJ-007, OBJ-008, ANM-032
void drawMarsBackground(double viewX) {
    Color crest[3], base[3];
    constexpr Color nightCrest[] = {{97, 97, 151}, {66, 66, 113}, {45, 46, 82}};
    constexpr Color nightBase[] = {{120, 105, 154}, {83, 70, 113}, {61, 49, 85}};
    for (int layer = 0; layer < 3; ++layer) {
        crest[layer] = mixColor(tintColor(Mars::RidgeTop[layer], sceneLight.ridgeTint), nightCrest[layer], sceneLight.night);
        base[layer] = mixColor(tintColor(Mars::RidgeBase[layer], sceneLight.ridgeTint), nightBase[layer], sceneLight.night);
    }
    drawMountainRange({{0, 316}, {57, 349}, {109, 343}, {149, 390}, {177, 415}, {206, 410},
                       {224, 391}, {247, 367}, {276, 369}, {344, 326}, {401, 346}, {469, 317},
                       {552, 343}, {608, 329}, {661, 361}, {673, 366}, {695, 359}, {751, 332},
                       {817, 319}, {891, 349}, {935, 340}, {1019, 379},
                       {1046, 373}, {1105, 335}, {1158, 365}, {1200, 358},
                       {1282, 339}, {1343, 359}, {1423, 393}, {1450, 385}, {1531, 348},
                       {1604, 361}, {1692, 340}, {1750, 316}},
                       viewX * 0.11, crest[0], base[0]);
    drawMountainRange({{0, 271}, {78, 290}, {133, 326}, {167, 320}, {215, 286},
                       {268, 288}, {348, 259}, {419, 282}, {475, 277}, {541, 315},
                       {580, 300}, {625, 307}, {689, 272}, {762, 282}, {810, 313},
                       {845, 308}, {897, 279}, {969, 263}, {1042, 311},
                       {1083, 303}, {1147, 315}, {1200, 291}, {1265, 281},
                       {1328, 309}, {1360, 304}, {1416, 275}, {1508, 324}, {1537, 316},
                       {1604, 280}, {1660, 271}},
                       viewX * 0.24, crest[1], base[1]);
    drawMountainRange({{0, 227}, {80, 232}, {153, 261}, {228, 243}, {302, 219},
                       {368, 229}, {432, 204}, {548, 219}, {623, 205}, {695, 221},
                       {775, 253}, {817, 248}, {889, 213}, {950, 227}, {1019, 209},
                       {1093, 238}, {1140, 244}, {1200, 226}, {1256, 213},
                       {1325, 248}, {1374, 241}, {1429, 218}, {1495, 214}, {1560, 227}},
                       viewX * 0.40, crest[2], base[2]);

    sceneTint = sceneLight.ridgeTint;
    constexpr double craterPeriod = 1560;
    constexpr Point craters[] = {{201, 139}, {711, 152}, {1090, 171}, {1420, 138}};
    const double scroll = viewX * 0.40;
    const double offset = scroll - craterPeriod * std::floor(scroll / craterPeriod);
    for (double left = -offset - craterPeriod; left < SceneWidth; left += craterPeriod) {
        for (const Point crater : craters) {
            const Point center = {left + crater.x, crater.y};
            const double radius = 83 + crater.x / 28;
            if (center.x + radius + 9 < 0 || center.x - radius - 9 > SceneWidth) {
                continue;
            }
            drawCrater(center, radius, 14 + crater.x / 181.0);
        }
    }
    sceneTint = Untinted;
}

double naturalTerrainY(double worldX) {
    const double distance = worldX - StartingX;
    const double t = std::min(std::abs(distance) / 420.0, 1.0);
    const double relief = 0.17 + 0.83 * t * t * (3.0 - 2.0 * t);
    const double hills = 84.0 * std::sin(distance / 134.0 - 0.70)
                       + 26.0 * std::sin(distance / 203.0 - 0.25)
                       + 11.0 * std::sin(distance / 62.0 + 0.33);
    return 195.0 + relief * hills;
}

double terrainTransition(double x, double start, double end, double a, double b, double slopeA, double slopeB) {
    const double t = std::clamp((x - start) / (end - start), 0.0, 1.0);
    const double blend = t * t * (3.0 - 2.0 * t);
    return a + (b - a) * blend +
           (end - start) * (slopeA * t * (1.0 - t) * (1.0 - t) + slopeB * t * t * (t - 1.0));
}

bool canyonOpening(double x) {
    return x > CanyonLeft && x < CanyonRight;
}

// OBJ-086, OBJ-087
double challengeTerrainY(double x) {
    const double leftApproach = CanyonLeft - CanyonPlatform;
    const double rightApproach = CanyonRight + CanyonPlatform;
    const double leftBlend = leftApproach - CanyonBlend;
    const double rightBlend = rightApproach + CanyonBlend;
    if (x >= leftBlend && x < leftApproach) {
        const double slope = 0.5 * (naturalTerrainY(leftBlend + 1.0) - naturalTerrainY(leftBlend - 1.0));
        return terrainTransition(x, leftBlend, leftApproach, naturalTerrainY(leftBlend), CanyonBankY, slope, 0.0);
    }
    if (x >= leftApproach && x <= rightApproach) {
        if (!canyonOpening(x)) return CanyonBankY;
        const double depth = std::clamp(std::min(x - CanyonLeft, CanyonRight - x) / CanyonWallWidth, 0.0, 1.0);
        return CanyonBankY + (CanyonFloorY - CanyonBankY) * depth;
    }
    if (x > rightApproach && x <= rightBlend) {
        const double slope = 0.5 * (naturalTerrainY(rightBlend + 1.0) - naturalTerrainY(rightBlend - 1.0));
        return terrainTransition(x, rightApproach, rightBlend, CanyonBankY, naturalTerrainY(rightBlend), 0.0, slope);
    }
    if (x >= HillApproachX && x < HillStartX) {
        const double slope = 0.5 * (naturalTerrainY(HillApproachX + 1.0) - naturalTerrainY(HillApproachX - 1.0));
        return terrainTransition(x, HillApproachX, HillStartX, naturalTerrainY(HillApproachX), HillBaseY, slope, 0.0);
    }
    if (x >= HillStartX && x < HillSummitX) {
        const double t = (x - HillStartX) / (HillSummitX - HillStartX);
        const double rise = t * t * t * (10.0 + t * (-15.0 + 6.0 * t));
        return HillBaseY + HillHeight * rise;
    }
    if (x >= HillSummitX && x <= HillPlateauEnd) return HillBaseY + HillHeight;
    if (x > HillPlateauEnd && x <= HillDescentEnd) {
        const double slope = 0.5 * (naturalTerrainY(HillDescentEnd + 1.0) - naturalTerrainY(HillDescentEnd - 1.0));
        return terrainTransition(x, HillPlateauEnd, HillDescentEnd, HillBaseY + HillHeight,
                                 naturalTerrainY(HillDescentEnd), 0.0, slope);
    }
    return naturalTerrainY(x);
}

const BridgeLayout& bridgeLayout(int index) {
    static BridgeLayout cache[4];
    BridgeLayout& bridge = cache[index % 4];
    if (bridge.index == index) return bridge;
    bridge = {index, -1.0, 0.0, 0.0};
    const double normalStart = FirstGravityZone + GravityZoneLength + index * GravityZoneSpacing;
    const double first = normalStart + BridgeApproach + 30.0;
    const double last = normalStart + GravityZoneSpacing - GravityZoneLength - BridgeLength - BridgeApproach - 45.0;
    double best = -1e9;
    for (double start = first; start <= last; start += 45.0) {
        const double center = start + BridgeLength * 0.5;
        const double rock = FirstBoulderX + std::max(0.0, std::round((center - FirstBoulderX) / BoulderSpacing)) * BoulderSpacing;
        const double colony = Mars::FirstColony + std::max(0.0, std::round((center - Mars::FirstColony) / Mars::ColonySpacing)) * Mars::ColonySpacing;
        const double reach = BridgeLength * 0.5 + BridgeApproach;
        if (std::abs(center - rock) < reach + BoulderMaxHalfWidth + 35.0 ||
            std::abs(center - colony) < reach + Mars::ColonyRadius + 35.0) continue;
        const double a = naturalTerrainY(start), b = naturalTerrainY(start + BridgeLength);
        const double height = (a + b) * 0.5;
        const double score = height - 1.1 * std::abs(a - b) + 0.55 * (height - naturalTerrainY(center));
        if (score > best) {
            bridge.start = start;
            bridge.leftY = a;
            bridge.rightY = b;
            best = score;
        }
        if (index == 0) break;
    }
    return bridge;
}

int bridgeAt(double x, double reach = 0.0) {
    if (x + reach < FirstBridgeBank) return -1;
    const double firstNormal = FirstGravityZone + GravityZoneLength;
    const int period = std::max(0, int(std::floor((x - firstNormal) / GravityZoneSpacing)));
    const int last = std::max(period, int(std::floor((x + reach - firstNormal) / GravityZoneSpacing)));
    for (int i = period; i <= last; ++i) {
        const BridgeLayout& bridge = bridgeLayout(i);
        if (bridge.start >= 0.0 && x >= bridge.start - reach && x <= bridge.start + BridgeLength + reach) return i;
    }
    return -1;
}

double bridgeBaseY(const BridgeLayout& bridge, double x) {
    return bridge.leftY + (bridge.rightY - bridge.leftY) * (x - bridge.start) / BridgeLength;
}

double bridgeTerrainY(const BridgeLayout& bridge, double x) {
    const double end = bridge.start + BridgeLength;
    const double base = bridgeBaseY(bridge, x);
    if (x < bridge.start || x > end) {
        const double distance = x < bridge.start ? bridge.start - x : x - end;
        const double blend = smoothRange(distance, 0.0, BridgeApproach);
        return base + (naturalTerrainY(x) - base) * blend;
    }
    const double depth = std::min(x - bridge.start, end - x);
    const double bottom = std::max(16.0, std::min(bridge.leftY, bridge.rightY) - 170.0)
                        + 4.0 * std::sin(x / 24.0) + 2.5 * std::sin(x / 13.0);
    const double cut = std::clamp(depth / BridgeWallWidth, 0.0, 1.0);
    return base + (bottom - base) * cut;
}

double terrainY(double x) {
    const int index = bridgeAt(x, BridgeApproach);
    return index < 0 ? challengeTerrainY(x) : bridgeTerrainY(bridgeLayout(index), x);
}

// ANM-102
Point bridgeDeckPoint(const BridgeLayout& bridge, int node, const BridgeMotion* forecast = nullptr) {
    const double x = bridge.start + node * BridgeStep;
    const BridgeMotion& motion = forecast ? *forecast : bridgeMotion;
    const double displacement = motion.index == bridge.index ? motion.deck[node].displacement : 0.0;
    return {x, bridgeBaseY(bridge, x) + displacement};
}

double bridgeDeckY(const BridgeLayout& bridge, double x, const BridgeMotion* forecast = nullptr) {
    const double position = std::clamp((x - bridge.start) / BridgeStep, 0.0, double(BridgeSegments));
    const int i = std::min(BridgeSegments - 1, int(position));
    const Point a = bridgeDeckPoint(bridge, i, forecast), b = bridgeDeckPoint(bridge, i + 1, forecast);
    return a.y + (b.y - a.y) * (position - i);
}

double drivingSurfaceY(double x, const BridgeMotion* forecast = nullptr) {
    const int index = bridgeAt(x, BridgeApproach);
    if (index < 0) return challengeTerrainY(x);
    const BridgeLayout& bridge = bridgeLayout(index);
    if (x >= bridge.start && x <= bridge.start + BridgeLength) return bridgeDeckY(bridge, x, forecast);
    return bridgeTerrainY(bridge, x);
}

double bridgeDeckVelocity(int index, double x) {
    if (index < 0 || bridgeMotion.index != index) return 0.0;
    const double position = std::clamp((x - bridgeLayout(index).start) / BridgeStep, 0.0, double(BridgeSegments));
    const int i = std::min(BridgeSegments - 1, int(position));
    return bridgeMotion.deck[i].velocity * (1.0 - position + i) +
           bridgeMotion.deck[i + 1].velocity * (position - i);
}

struct Boulder {
    Point rim[7];
    double x;
};

int nearbyBoulder(double x, double reach) {
    if (std::abs(x - GiantBoulderX) <= GiantBoulderHalfWidth + reach) return GiantBoulderIndex;
    const int index = int(std::floor((x - FirstBoulderX) / BoulderSpacing + 0.5));
    return index >= 0 && std::abs(x - (FirstBoulderX + index * BoulderSpacing)) <= BoulderMaxHalfWidth + reach ?
        index : -1;
}

Boulder boulderAt(int index) {
    const bool giant = index == GiantBoulderIndex;
    const double x = giant ? GiantBoulderX : FirstBoulderX + index * BoulderSpacing;
    const bool large = index % 2 == 0;
    const unsigned pattern = unsigned(index) * 2654435761u;
    const double width = giant ? GiantBoulderHalfWidth : large ? 66.0 + pattern % 7 : 43.0 + pattern % 5;
    const double height = giant ? GiantBoulderHeight :
                          index == 0 ? 41.0 : large ? 55.0 + (pattern >> 12) % 8 : 25.0 + (pattern >> 12) % 5;
    constexpr Point profiles[][7] = {
        {{-1.0, -0.04}, {-0.76, 0.18}, {-0.40, 0.78}, {-0.10, 1.0}, {0.33, 0.80}, {0.72, 0.22}, {1.0, -0.04}},
        {{-1.0, -0.04}, {-0.75, 0.18}, {-0.35, 0.77}, {-0.06, 1.0}, {0.32, 0.85}, {0.73, 0.24}, {1.0, -0.04}},
        {{-1.0, -0.04}, {-0.78, 0.14}, {-0.44, 0.78}, {-0.10, 1.0}, {0.34, 0.81}, {0.74, 0.20}, {1.0, -0.04}}
    };
    Boulder boulder = {};
    boulder.x = x;
    for (int i = 0; i < 7; ++i) {
        const Point profile = profiles[giant ? 2 : int(large)][i];
        const double px = x + width * profile.x;
        boulder.rim[i] = {px, terrainY(px) + height * profile.y};
    }
    return boulder;
}

double boulderSurfaceY(const Boulder& boulder, double x, double ground) {
    for (int i = 1; i < 7; ++i) {
        const Point a = boulder.rim[i - 1], b = boulder.rim[i];
        if (x >= a.x && x <= b.x) {
            return std::max(ground, a.y + (b.y - a.y) * (x - a.x) / (b.x - a.x));
        }
    }
    return ground;
}

double trackSurfaceY(double x) {
    const double ground = drivingSurfaceY(x);
    const int index = nearbyBoulder(x, 0.0);
    return index == -1 ? ground : boulderSurfaceY(boulderAt(index), x, ground);
}

// OBJ-071, OBJ-085
void drawBoulder(int index) {
    const Boulder boulder = boulderAt(index);
    const Point* rim = boulder.rim;
    const double baseY = terrainY(boulder.x) - 3.0;
    const Point base = {boulder.x, baseY};
    const Point center = {boulder.x - (rim[6].x - rim[0].x) * 0.13,
                          baseY + (rim[3].y - baseY) * 0.43};
    constexpr Color facetColors[] = {{150, 72, 52}, {205, 112, 72}, {172, 87, 62},
                                     {137, 63, 53}, {105, 44, 47}, {84, 37, 46}};
    drawPolygon({79, 32, 43}, {rim[0], rim[1], rim[2], rim[3], rim[4], rim[5], rim[6], base});
    for (int i = 0; i < 6; ++i) {
        drawFacet(mixColor(facetColors[i], {66, 32, 41}, 0.49), facetColors[i],
                  {base, rim[i], rim[i + 1]});
    }
    drawFacet({150, 64, 53}, {237, 143, 91}, {rim[1], rim[2], rim[3], center});
    drawFacet({113, 50, 48}, {185, 87, 64}, {rim[3], rim[4], rim[5], center});
    drawBeam({rim[2].x, rim[2].y - 1.1}, {rim[3].x, rim[3].y - 1.1}, 1.0, {252, 177, 112});
    drawBeam(rim[3], center, 0.95, {102, 49, 48});
    drawBeam(center, {boulder.x + 5.0, baseY + 3.0}, 0.85, {100, 47, 47});
    if (index == GiantBoulderIndex) {
        const Point vein = {center.x + 20, center.y + 8};
        drawBeam(rim[2], vein, 2.5, {230, 135, 77});
        drawBeam(vein, rim[4], 1.8, {200, 99, 69});
        drawFacet({118, 48, 40}, {240, 153, 94},
                  {{center.x + 8, center.y}, vein, {center.x + 40, center.y - 6}, {center.x + 20, center.y - 10}});
    }
}

// OBJ-071
void drawBoulders(double viewX) {
    const int first = std::max(0, int(std::ceil((viewX - BoulderMaxHalfWidth - FirstBoulderX) / BoulderSpacing)));
    const int last = int(std::floor((viewX + SceneWidth + BoulderMaxHalfWidth - FirstBoulderX) / BoulderSpacing));
    sceneTint = mixColor(sceneLight.ridgeTint, {141, 176, 244}, sceneLight.night);
    for (int index = first; index <= last; ++index) drawBoulder(index);
    if (GiantBoulderX + GiantBoulderHalfWidth >= viewX && GiantBoulderX - GiantBoulderHalfWidth <= viewX + SceneWidth)
        drawBoulder(GiantBoulderIndex);
    sceneTint = Untinted;
}

double colonyCenter(int index) {
    return Mars::FirstColony + index * Mars::ColonySpacing;
}

int colonyAt(double x) {
    const int index = int(std::floor((x - Mars::FirstColony) / Mars::ColonySpacing + 0.5));
    return index >= 0 && std::abs(x - colonyCenter(index)) <= Mars::ColonyRadius ? index : -1;
}

// OBJ-010
void drawRock(double x, double size) {
    const double left = x - size;
    const double right = x + size;
    const Point leftBase = {left, terrainY(left) - 2.5};
    const Point rightBase = {right, terrainY(right) - 2.5};
    const Point tip = {x - 0.32 * size, terrainY(x - 0.32 * size) + 0.6 * size};
    const Point shoulder = {x + 0.46 * size, terrainY(x + 0.46 * size) + 0.43 * size};

    const double facetX = x + 0.2 * size;
    const Point facet = {facetX, terrainY(facetX) + 0.08 * size};
    drawFacet({100, 39, 48}, {177, 74, 56}, {leftBase, tip, shoulder, rightBase});
    drawFacet({171, 77, 51}, {255, 165, 98}, {leftBase, tip, facet});
    drawFacet({128, 51, 46}, {209, 103, 69}, {tip, shoulder, facet});
}

// OBJ-009
void drawSoil(double viewX) {
    constexpr int sampleCount = (SceneWidth + TerrainStep - 1) / TerrainStep + 2;
    const double firstX = std::floor(viewX / TerrainStep) * TerrainStep;
    double heights[sampleCount], ripples[sampleCount];
    for (int i = 0; i < sampleCount; ++i) {
        const double x = firstX + i * TerrainStep;
        heights[i] = terrainY(x);
        ripples[i] = std::sin(x / 76.0);
    }

    for (unsigned band = 1; band < sizeof(Mars::Soil) / sizeof(Mars::Soil[0]); ++band) {
        Color colors[2];
        for (unsigned edge = 0; edge < 2; ++edge) {
            const Color day = Mars::Soil[band - 1 + edge].color;
            const Color night = {GLubyte(17 + day.red * 0.51), GLubyte(28 + day.red * 0.38),
                                 GLubyte(49 + day.red * 0.46)};
            colors[edge] = mixColor(tintColor(day, sceneLight.ridgeTint), night, sceneLight.night);
        }
        glBegin(GL_QUAD_STRIP);
        for (int i = 0; i < sampleCount; ++i) {
            for (unsigned edge = 0; edge < 2; ++edge) {
                const SoilLayer& layer = Mars::Soil[band - 1 + edge];
                setColor(colors[edge]);
                const double y = std::max(0.0, heights[i] - layer.depth - layer.ripple * ripples[i]);
                glVertex2d(firstX + i * TerrainStep, y);
            }
        }
        glEnd();
    }
}

// OBJ-009, OBJ-010
void drawTerrain(double viewX) {
    drawSoil(viewX);
    sceneTint = mixColor(sceneLight.ridgeTint, {141, 176, 244}, sceneLight.night);
    const int firstRock = int(std::floor(viewX / RockSpacing)) - 1;
    const int lastRock = int(std::floor((viewX + SceneWidth) / RockSpacing)) + 1;
    for (int i = firstRock; i <= lastRock; ++i) {
        const unsigned pattern = unsigned(i) * 2654435761u;
        const double x = i * RockSpacing + 18.0 + (pattern >> 25) * 0.53;
        const double size = 5.0 + ((pattern >> 16) % 16);
        drawRock(x, size);
        if ((pattern >> 29) % 3 != 2) {
            drawRock(x + size * 1.23 + 4, size * 0.41);
            drawRock(x + size * 2.02 + 6, size * 0.24);
        }

        glEnable(GL_BLEND);
        for (int layer = 0; layer < 3; ++layer) {
            const unsigned seed = pattern ^ (unsigned(layer + 1) * 2246822519u);
            if ((seed >> 19) % 7 == 0) {
                continue;
            }
            const double start = x + int(seed % 45) - 22;
            const double width = 19.0 + (seed >> 26) * 0.94;
            const double depth = 18.0 + layer * 30 + (seed >> 23) % 26;
            const double pivot = start + width * (0.38 + 0.03 * (seed % 8));
            const Point a = {start, terrainY(start) - depth};
            const Point b = {pivot, terrainY(pivot) - depth + int((seed >> 17) % 14) - 8};
            const Point c = {start + width, terrainY(start + width) - depth - 4};
            drawBeam(a, b, 1.1 + (seed % 3) * 0.20, {83, 28, 38, 102});
            drawBeam(b, c, 1.0, {83, 28, 38, 82});
            if ((seed >> 21) % 3 == 0) {
                const Point end = {pivot + 10 + seed % 8, b.y - 5.0 - (seed >> 8) % 7};
                drawBeam(b, end, 1.0, {83, 28, 38, 88});
            }
            drawBeam({a.x, a.y - 1.5}, {b.x, b.y - 1.5}, 0.8, {247, 136, 77, 66});
        }
        glDisable(GL_BLEND);
    }
    sceneTint = Untinted;
}

// OBJ-079
void drawBridgeCanyon(const BridgeLayout& bridge) {
    sceneTint = mixColor(sceneLight.ridgeTint, {141, 176, 244}, sceneLight.night);
    for (int side : {-1, 1}) {
        const double edge = side < 0 ? bridge.start : bridge.start + BridgeLength;
        const double inward = -side;
        for (int i = 0; i < 8; ++i) {
            const double a = edge + inward * BridgeWallWidth * i / 8.0;
            const double b = edge + inward * BridgeWallWidth * (i + 1) / 8.0;
            const double topA = terrainY(a), topB = terrainY(b);
            const double depthA = 16.0 + (i * 17 % 23);
            const double depthB = 16.0 + ((i + 1) * 17 % 23);
            const Point lowerA = {a - inward * 4.0, std::max(0.0, topA - depthA)};
            const Point lowerB = {b - inward * 4.0, std::max(0.0, topB - depthB)};
            const Color shade = mixColor({95, 32, 44}, {56, 50, 75}, sceneLight.night);
            const Color light = mixColor({167, 65, 55}, {102, 99, 130}, sceneLight.night);
            drawFacet(shade, light, {{a, topA - 0.7}, {b, topB - 0.7}, lowerB, lowerA});
            drawBeam({a, topA - 4.0}, {b, topB - 4.0}, 1.3, mixColor({231, 115, 75}, {144, 141, 170}, sceneLight.night));
            drawBeam(lowerA, lowerB, 1.0, shade);
        }
    }
    sceneTint = Untinted;
}

// OBJ-080
void drawBridgeTower(Point base) {
    const Point top = {base.x, base.y + 132.0};
    drawPlate({base.x - 21, base.y - 18, base.x + 21, base.y + 3}, 4, {46, 35, 47}, {130, 113, 112});
    for (double x : {base.x - 9.0, base.x + 9.0}) {
        drawMetal({x - 6, base.y - 2, x + 6, top.y}, {43, 43, 58}, {136, 148, 158});
        drawBeam({x - 3, base.y + 5}, {x - 3, top.y - 3}, 1.5, {206, 208, 210});
    }
    for (int i = 0; i < 5; ++i) {
        const double y = base.y + 5 + i * 24.0;
        drawBeam({base.x - 9, y}, {base.x + 9, y + 23}, 3.4, {55, 65, 81});
        drawBeam({base.x + 9, y}, {base.x - 9, y + 23}, 2.4, {126, 135, 144});
        drawMetal({base.x - 16, y - 2, base.x + 16, y + 3}, {69, 68, 78}, {183, 180, 177});
        for (double x : {base.x - 11, base.x + 11}) drawDisk({x, y}, 1.6, RoverIvory, {69, 70, 88});
    }
    drawPlate({top.x - 19, top.y - 4, top.x + 19, top.y + 8}, 3, {71, 72, 83}, {193, 190, 179});
    drawRect({top.x - 14, top.y + 2, top.x + 14, top.y + 5}, RoverOrange);
    drawDisk({top.x, top.y + 6}, 3.2, LightGold, RoverOrange);
    if (sceneLight.lamps > 0.0) {
        glEnable(GL_BLEND);
        drawDisk({top.x, top.y + 6}, 17.0, withOpacity({255, 186, 94, 118}, sceneLight.lamps), {255, 164, 86, 0});
        glDisable(GL_BLEND);
    }
}

// OBJ-081, ANM-103
void drawBridgeCables(const BridgeLayout& bridge) {
    const auto cable = [&](double t) {
        const double x = bridge.start + BridgeLength * t;
        const double deflection = bridgeDeckY(bridge, x) - bridgeBaseY(bridge, x);
        return Point{x, bridgeBaseY(bridge, x) + 132.0 - 92.0 * 4.0 * t * (1.0 - t) + 0.65 * deflection};
    };
    for (int i = 1; i < BridgeSegments; ++i) {
        const Point deck = bridgeDeckPoint(bridge, i);
        const Point top = cable(double(i) / BridgeSegments);
        drawBeam({deck.x, deck.y - 2}, top, 3.0, {47, 47, 61});
        drawBeam({deck.x - 0.5, deck.y}, {top.x - 0.5, top.y}, 0.9, {177, 180, 186});
    }
    for (int i = 0; i < BridgeSegments * 2; ++i) {
        const Point a = cable(double(i) / (BridgeSegments * 2));
        const Point b = cable(double(i + 1) / (BridgeSegments * 2));
        drawBeam(a, b, 6.0, {39, 39, 54});
        drawBeam({a.x, a.y + 0.9}, {b.x, b.y + 0.9}, 2.5, {143, 155, 166});
    }
}

// OBJ-082, ANM-104
void drawBridgeDeck(const BridgeLayout& bridge) {
    for (int i = 0; i < BridgeSegments; ++i) {
        const Point a = bridgeDeckPoint(bridge, i);
        const Point b = bridgeDeckPoint(bridge, i + 1);
        const double angle = std::atan2(b.y - a.y, b.x - a.x);
        const double length = std::hypot(b.x - a.x, b.y - a.y);
        const Point jointA = {a.x, a.y - 13}, jointB = {b.x, b.y - 13};
        const Point bottomA = {a.x, a.y - 26}, bottomB = {b.x, b.y - 26};
        drawFacet({50, 45, 60}, {153, 154, 163}, {a, b, jointB, jointA});
        drawBeam(jointA, jointB, 2.8, {41, 40, 56});
        drawBeam(jointA, bottomB, 3.1, {93, 99, 116});
        drawBeam(bottomA, jointB, 2.7, {67, 75, 93});
        drawBeam(bottomA, bottomB, 3.0, {45, 47, 61});
        glPushMatrix();
        glTranslated(a.x, a.y, 0);
        glRotated(angle * DegreesPerRadian, 0, 0, 1);
        drawMetal({1.0, -6.5, length - 1.0, -1.0}, {75, 79, 94}, {181, 186, 190});
        drawRect({2, -3.5, length - 2, -2}, i % 4 == 0 ? RoverOrange : Color{112, 128, 145});
        drawDisk({3, -8.8}, 1.8, {211, 209, 200}, {75, 80, 96});
        drawDisk({length - 3, -8.8}, 1.8, {211, 209, 200}, {75, 80, 96});
        glPopMatrix();
        drawDisk(jointA, 3.0, {165, 168, 173}, {52, 53, 68});
        if (i == BridgeSegments - 1) drawDisk(jointB, 3.0, {165, 168, 173}, {52, 53, 68});
    }
}

// OBJ-079, OBJ-080, OBJ-081, OBJ-082
void drawBridges(double viewX) {
    const double firstNormal = FirstGravityZone + GravityZoneLength;
    const int first = std::max(0, int(std::floor((viewX - firstNormal) / GravityZoneSpacing)));
    const int last = int(std::floor((viewX + SceneWidth - firstNormal) / GravityZoneSpacing));
    for (int i = first; i <= last; ++i) {
        const BridgeLayout& bridge = bridgeLayout(i);
        if (bridge.start < 0.0 || bridge.start > viewX + SceneWidth + 30 ||
            bridge.start + BridgeLength < viewX - 30) continue;
        drawBridgeCanyon(bridge);
        sceneTint = sceneLight.roverTint;
        drawBridgeTower({bridge.start, bridge.leftY});
        drawBridgeTower({bridge.start + BridgeLength, bridge.rightY});
        drawBridgeCables(bridge);
        drawBridgeDeck(bridge);
        sceneTint = Untinted;
    }
}

// OBJ-086
void drawOpenCanyon() {
    sceneTint = mixColor(sceneLight.ridgeTint, {141, 176, 244}, sceneLight.night);
    const Color dark = mixColor({82, 30, 42}, {49, 48, 72}, sceneLight.night);
    const Color light = mixColor({161, 61, 51}, {98, 98, 128}, sceneLight.night);
    for (int side : {-1, 1}) {
        const double edge = side < 0 ? CanyonLeft : CanyonRight;
        const double inward = -side;
        for (int i = 0; i < 6; ++i) {
            const double a = edge + inward * CanyonWallWidth * i / 6.0;
            const double b = edge + inward * CanyonWallWidth * (i + 1) / 6.0;
            const double ya = terrainY(a), yb = terrainY(b);
            const Point lowerA = {a - inward * 4.0, std::max(0.0, ya - 14.0 - (i * 17 % 23))};
            const Point lowerB = {b - inward * 4.0, std::max(0.0, yb - 14.0 - ((i + 1) * 17 % 23))};
            drawFacet(dark, light, {{a, ya - 0.9}, {b, yb - 0.9}, lowerB, lowerA});
            drawBeam(lowerA, lowerB, 1.2, dark);
        }
        const double mark = edge + side * 62.0;
        drawRect({mark - 52.0, CanyonBankY - 4.0, mark + 52.0, CanyonBankY - 0.6}, {49, 37, 49});
        for (int i = 0; i < 6; ++i) {
            const double x = mark - 49.0 + i * 17.0;
            drawPolygon(LightGold, {{x, CanyonBankY - 3.5}, {x + 7, CanyonBankY - 3.5},
                                   {x + 12, CanyonBankY - 0.8}, {x + 5, CanyonBankY - 0.8}});
        }
    }
    sceneTint = Untinted;
}

// OBJ-088
void drawSurvivalMarker(double x, const char* label, Color accent) {
    const double y = drivingSurfaceY(x);
    drawMetal({x - 3, y - 2, x + 3, y + 60}, {65, 58, 70}, {166, 164, 170});
    drawPlate({x - 53, y + 57, x + 53, y + 83}, 4, {34, 29, 44}, {64, 49, 64});
    drawRect({x - 51, y + 80, x + 51, y + 83}, accent);
    drawDisk({x - 46, y + 63}, 1.5, RoverIvory, Ink);
    drawDisk({x + 46, y + 77}, 1.5, RoverIvory, Ink);
    drawText({x, y + 66}, label, 10, accent, true);
}

// OBJ-086, OBJ-087, OBJ-088
void drawSurvivalChallenges(double viewX) {
    const auto visible = [&](double x) { return x >= viewX - 58.0 && x <= viewX + SceneWidth + 58.0; };
    if (viewX < CanyonRight + 120.0 && viewX + SceneWidth > CanyonLeft - 120.0) drawOpenCanyon();
    if (visible(GiantBoulderX - GiantBoulderHalfWidth - 205.0))
        drawSurvivalMarker(GiantBoulderX - GiantBoulderHalfWidth - 205.0, "GIANT ROCK", LightGold);
    if (visible(CanyonLeft - 460.0)) drawSurvivalMarker(CanyonLeft - 460.0, "CANYON AHEAD", LightGold);
    if (visible(CanyonJumpMarker - 75.0)) drawSurvivalMarker(CanyonJumpMarker - 75.0, "JUMP  J + D", NitroBlue);
    if (visible(CanyonRight + 70.0)) drawSurvivalMarker(CanyonRight + 70.0, "LANDING", EnergyMint);
    if (visible(HillApproachX - 60.0)) drawSurvivalMarker(HillApproachX - 60.0, "STEEP HILL", LightGold);
    if (visible(HillSummitX + 10.0)) drawSurvivalMarker(HillSummitX + 10.0, "SUMMIT", EnergyMint);
}

unsigned sectionMask(int section) {
    constexpr int hillSupplySection = int((HillSupplyX - StartingX) / TrackSection);
    return (EnergyBit - 1u) | (section % 2 == 0 || section == hillSupplySection ? EnergyBit : 0u);
}

template<typename Visit>

void visitTrack(double left, double right, Visit visit) {
    const int first = std::max(0, int(std::floor((left - StartingX) / TrackSection)));
    const int last = int(std::floor((right - StartingX) / TrackSection));
    for (int section = first; section <= last; ++section) {
        const unsigned seed = (unsigned(section) + 1u) * 2654435761u;
        const double base = StartingX + section * TrackSection;
        const auto emit = [&](double offset, ObjectKind kind, unsigned bit = 0) {
            const double x = base + offset;
            if (kind == ObjectKind::Rock &&
                (bridgeAt(x, 24.0) >= 0 || (x >= CanyonLeft - 24.0 && x <= CanyonRight + 24.0) ||
                 std::abs(x - GiantBoulderX) <= GiantBoulderHalfWidth + 24.0 ||
                 (x >= HillApproachX && x <= HillPlateauEnd))) return;
            if (x >= left && x <= right) {
                visit(TrackObject{x, section, bit, kind});
            }
        };
        for (int i = 0; i < CoinsPerSection; ++i) {
            emit(170.0 + 46.0 * i + int(seed % 45) - 22, ObjectKind::Coin, 1u << i);
        }
        emit(474.0 + ((seed >> 16) % 59), ObjectKind::Rock);
        if (sectionMask(section) & EnergyBit) {
            double offset = 651.0 + ((seed >> 24) % 45);
            for (double x : {GiantSupplyX, CanyonSupplyX, HillSupplyX}) {
                if (x >= base && x < base + TrackSection) offset = x - base;
            }
            emit(offset, ObjectKind::Energy, EnergyBit);
        }
    }
}

bool collected(const TrackObject& object) {
    if (object.section < clearedSections) {
        return true;
    }
    const auto entry = pendingPickups.find(object.section);
    return entry != pendingPickups.end() && (entry->second & object.bit);
}

Point pickupCenter(const TrackObject& object) {
    return {object.x, drivingSurfaceY(object.x) + (object.kind == ObjectKind::Coin ? 53.0 : 49.0)};
}

// OBJ-039
void drawCoin(Point center, double width) {
    drawEllipse({center.x + 1.1, center.y - 0.7}, width + 1.0, 12.5,
                {172, 83, 33}, {123, 46, 28});
    drawEllipse(center, width, 12.5, {255, 222, 109}, {235, 156, 48});
    drawEllipse(center, width * 0.72, 9.6, {255, 203, 69}, {198, 94, 32});
    drawPolygon({255, 243, 167}, {{center.x, center.y + 5.8}, {center.x + width * 0.33, center.y},
                                  {center.x, center.y - 5.6}, {center.x - width * 0.33, center.y}});
}

// OBJ-040
void drawEnergyCell(Point center) {
    glPushMatrix();
    glTranslated(center.x, center.y, 0);
    drawPolygon(Ink, {{-12, -12}, {-17, -7}, {-17, 7}, {-12, 12}, {12, 12},
                      {17, 7}, {17, -7}, {12, -12}});
    drawRect({-16, -7, -12, 7}, {142, 150, 162});
    drawMetal({-11, -8, 10, 8}, {30, 108, 111}, EnergyMint);
    drawRect({10, -5, 16, 5}, {194, 211, 200});
    drawRect({-6.5, -2, 2.5, 2}, {238, 255, 227});
    drawRect({-4, -4.5, 0, 4.5}, {238, 255, 227});
    glPopMatrix();
}

// OBJ-041
void drawObstacle(double x) {
    const double y = terrainY(x);
    const Point left = {x - 19, terrainY(x - 19) - 2};
    const Point right = {x + 20, terrainY(x + 20) - 2};
    const Point crown = {x - 5, y + 25};
    const Point shoulder = {x + 11, y + 20};
    const Point facet = {x + 1, y + 8};
    drawPolygon({71, 31, 44}, {left, crown, shoulder, right});
    drawPolygon({196, 100, 71}, {left, crown, facet});
    drawPolygon({240, 152, 96}, {crown, shoulder, facet});
    drawPolygon({127, 53, 54}, {facet, shoulder, right});
}

// OBJ-042, ANM-050
void drawCheckpoints(double viewX) {
    const int first = std::max(1, int(std::ceil((viewX - StartingX - 32.0) / CheckpointSpacing)));
    const int last = int((viewX + SceneWidth - StartingX + 32.0) / CheckpointSpacing);
    for (int i = first; i <= last; ++i) {
        const double x = StartingX + i * CheckpointSpacing;
        const double y = drivingSurfaceY(x);
        const Color accent = i <= reachedCheckpoint ? EnergyMint : LightGold;
        drawRect({x - 3, y, x + 3, y + 70}, {147, 143, 146});
        drawMetal({x - 31, y + 48, x + 31, y + 74}, Ink, {55, 46, 65});
        drawRect({x - 31, y + 72, x + 31, y + 74}, accent);
        char label[24];
        std::snprintf(label, sizeof(label), "%.0f M", i * CheckpointMeters);
        drawText({x, y + 56}, label, 9, accent, true);
    }
}

// OBJ-039, OBJ-040, OBJ-041, OBJ-042, ANM-049
void drawTrackObjects(double viewX) {
    drawCheckpoints(viewX);
    visitTrack(viewX - 30, viewX + SceneWidth + 30, [](const TrackObject& object) {
        if (object.kind == ObjectKind::Rock) {
            drawObstacle(object.x);
        } else if (!collected(object)) {
            const Point center = pickupCenter(object);
            if (object.kind == ObjectKind::Coin) {
                const double width = 4.5 + 5.7 * std::abs(std::cos(arcadeTime * 5.4 + object.x * 0.019));
                drawCoin(center, width);
            } else {
                drawEnergyCell(center);
            }
        }
    });
}

// OBJ-012
void drawGravityMarker(double x, bool entrance) {
    const double y = terrainY(x);
    drawBeam({x, y}, {x, y + 80}, 8, Ink);
    drawBeam({x - 1.5, y + 7}, {x - 1.5, y + 72}, 1.9, entrance ? GravityCyan : GravityViolet);
    drawPlate({x - 42, y + 74, x + 42, y + 104}, 4, {29, 33, 61}, {57, 54, 88});
    drawRect({x - 40, y + 101, x + 40, y + 103}, entrance ? GravityCyan : GravityViolet);
    drawText({x, y + 84}, entrance ? "LOW G" : "NORMAL G", 9, RoverIvory, true);
}

// OBJ-011, OBJ-012, ANM-034
void drawGravityZones(double viewX) {
    const int first = std::max(0, int(std::floor((viewX - FirstGravityZone - GravityZoneLength - 48) / GravityZoneSpacing)));
    const int last = int(std::floor((viewX + SceneWidth + 48 - FirstGravityZone) / GravityZoneSpacing));
    for (int zone = first; zone <= last; ++zone) {
        const double left = FirstGravityZone + zone * GravityZoneSpacing;
        if (left + GravityZoneLength + 48 < viewX) {
            continue;
        }
        glEnable(GL_BLEND);
        for (int band = 0; band < 2; ++band) {
            glBegin(GL_QUAD_STRIP);
            for (int i = 0; i <= 48; ++i) {
                const double t = i / 48.0;
                const double x = left + GravityZoneLength * t;
                const double y = terrainY(x);
                const double intensity = gravityZoneStrength(x);
                const Color hue = mixColor(GravityCyan, GravityViolet, t);
                if (band == 0) {
                    setColor({hue.red, hue.green, hue.blue, 0});
                    glVertex2d(x, y - 22);
                    setColor({hue.red, hue.green, hue.blue, GLubyte(85 * intensity)});
                    glVertex2d(x, y + 0.8);
                } else {
                    setColor({hue.red, hue.green, hue.blue, GLubyte(49 * intensity)});
                    glVertex2d(x, y + 0.8);
                    setColor({hue.red, hue.green, hue.blue, 0});
                    glVertex2d(x, y + 202);
                }
            }
            glEnd();
        }
        for (unsigned i = 1; i <= 19; ++i) {
            const unsigned seed = (i + unsigned(zone) * 23u) * 2654435761u;
            const double x = left + 46 + (seed % 864) + 5 * std::sin(arcadeTime * 0.96 + i);
            const double y = terrainY(x) + 27 + (seed >> 25) + 9 * std::sin(arcadeTime * 1.5 + 0.9 * i);
            const auto alpha = GLubyte(156 * gravityZoneStrength(x));
            drawDisk({x, y}, 1.5 + 0.32 * (i % 4), {154, 225, 255, alpha}, {158, 153, 255, 0});
        }
        for (int i = 0; i < 3; ++i) {
            const double x = left + GravityZoneLength * (0.21 + i * 0.28);
            const double y = terrainY(x) + 62 + 15 * i + 9 * std::sin(arcadeTime * 1.2 + i * 1.7);
            const double size = 8.0 + (i % 2) * 5.0;
            drawEllipse({x, y - size * 0.4}, size * 2.0, size * 1.1, {118, 183, 255, 79}, {146, 112, 255, 0});
            drawFacet({83, 70, 106}, {171, 146, 172}, {{x - size, y - 1}, {x - 3, y + size},
                      {x + size, y + size * 0.35}, {x + 5, y - size * 0.55}});
            drawFacet({107, 161, 202}, {191, 181, 190}, {{x - size, y - 1}, {x - 3, y + size}, {x + 4, y + 1}});
        }
        glDisable(GL_BLEND);
        drawGravityMarker(left, true);
        drawGravityMarker(left + GravityZoneLength, false);
    }
}

namespace Mars {
enum class Structure { Lab, Habitat, Tower, Container, Dish, Array, Antenna, Flag, Wreck };
struct SiteProp {
    Structure kind;
    double offset, scale;
};
constexpr SiteProp ColonyPlans[][8] = {
    {{Structure::Tower, -178, 0.74}, {Structure::Array, -125, 0.85}, {Structure::Lab, -16, 1.05},
     {Structure::Dish, 111, 0.96}, {Structure::Antenna, 183, 0.79}, {Structure::Container, 187, 0.65},
     {Structure::Wreck, 250, 0.69}, {Structure::Flag, -81, 0.83}},
    {{Structure::Antenna, -188, 0.98}, {Structure::Container, -126, 0.94}, {Structure::Container, -61, 0.70},
     {Structure::Wreck, 8, 1.07}, {Structure::Habitat, 75, 0.97}, {Structure::Dish, 154, 0.77},
     {Structure::Array, 226, 0.90}, {Structure::Wreck, -238, 0.61}},
    {{Structure::Habitat, -192, 0.71}, {Structure::Array, -126, 1.00}, {Structure::Tower, -22, 1.19},
     {Structure::Flag, 19, 0.63}, {Structure::Lab, 104, 0.69}, {Structure::Antenna, 187, 0.68},
     {Structure::Container, 214, 0.55}, {Structure::Wreck, -252, 0.91}},
    {{Structure::Dish, -221, 0.88}, {Structure::Habitat, -139, 0.70}, {Structure::Flag, -72, 0.83},
     {Structure::Habitat, 20, 1.18}, {Structure::Array, 118, 0.84}, {Structure::Antenna, 176, 0.89},
     {Structure::Wreck, 226, 0.90}, {Structure::Container, 103, 0.56}}
};
constexpr const char* StationMarks[] = {"ARES / 01", "SEC / 07", "OLYMPUS", "HAB / 09"};
}

constexpr Color ColonySteel = {102, 102, 124};
constexpr Color ColonyEdge = {168, 148, 140};
constexpr Color ColonyDark = {49, 44, 65};
constexpr Color ColonyRust = {152, 88, 75};

// OBJ-023, ANM-039
void drawColonyLamp(Point center, bool amber, double time) {
    const double pulse = 0.32 + 0.68 * smoothRange(std::cos(time * 2.28), 0.45, 0.96);
    const Color light = amber ? Color{255, 182, 99} : Color{124, 209, 255};
    const Color tint = sceneTint;
    sceneTint = Untinted;
    glEnable(GL_BLEND);
    drawEllipse(center, 19, 11, withOpacity(light, pulse * (0.17 + 0.47 * sceneLight.night)), withOpacity(light, 0));
    drawEllipse(center, 3.4, 1.85, withOpacity(light, pulse * 0.90), withOpacity(light, pulse * 0.30));
    glDisable(GL_BLEND);
    sceneTint = tint;
}

// OBJ-014, OBJ-015, OBJ-016
void drawBrokenPane(double x, double y, double width, double height, bool powered) {
    drawRect({x - 2, y - 2, x + width + 2, y + height + 2}, ColonyDark);
    drawMetal({x, y, x + width, y + height}, {37, 43, 72}, powered ? Color{105, 139, 159} : Color{86, 103, 131});
    drawBeam({x + width * 0.46, y}, {x + width * 0.46, y + height}, 1.15, ColonySteel);
    drawPolygon({38, 36, 55}, {{x + width, y}, {x + width, y + height * 0.79},
                {x + width * 0.78, y + height * 0.40}, {x + width * 0.65, y}});
    const Point crack = {x + width * 0.78, y + height * 0.40};
    drawBeam(crack, {x + width * 0.59, y + height}, 0.78, {183, 176, 177});
    drawBeam(crack, {x + width * 0.47, y + height * 0.58}, 0.65, {145, 147, 163});
}

// OBJ-014
void drawResearchLab(const char* marking, double time) {
    drawFacet(ColonyDark, {125, 114, 132}, {{-86, -18}, {84, -18}, {84, 66}, {57, 94}, {-65, 94}, {-86, 68}});
    drawFacet(ColonySteel, ColonyEdge, {{-77, 3}, {62, 3}, {62, 66}, {51, 83}, {-58, 83}, {-77, 63}});
    drawFacet({65, 58, 78}, {121, 99, 112}, {{62, 3}, {84, 8}, {84, 66}, {57, 94}, {51, 83}, {62, 66}});
    drawFacet(ColonySteel, {190, 157, 141}, {{-77, 63}, {-58, 84}, {52, 85}, {60, 74}, {-56, 73}});
    drawBeam({-77, 64}, {59, 66}, 2.3, {195, 169, 151});
    drawRect({-79, 60, 62, 64}, ColonyRust);
    drawRect({-79, 13, 61, 25}, {84, 72, 90});
    drawPolygon({118, 76, 83}, {{-76, 16}, {-76, 55}, {-69, 46}, {-65, 30}, {-42, 21}, {-49, 16}});
    drawPolygon(ColonyRust, {{25, 24}, {48, 23}, {47, 37}, {55, 40}, {55, 50}, {59, 45}, {59, 24}});
    drawBrokenPane(-68, 36, 40, 17, false);
    drawBrokenPane(-20, 36, 38, 17, true);
    drawRect({27, 9, 50, 52}, ColonyDark);
    drawMetal({30, 10, 46, 49}, {72, 66, 85}, {132, 120, 129});
    drawRect({35, 19, 39, 43}, {85, 81, 102});
    drawBeam({31, 31}, {35, 32}, 1.3, ColonyEdge);
    drawBeam({67, 61}, {71, 45}, 1.5, ColonyDark);
    drawBeam({71, 45}, {68, 37}, 1.1, ColonyDark);
    drawBeam({71, 45}, {78, 38}, 0.9, ColonyDark);
    drawMetal({-62, 68, -8, 80}, {67, 61, 83}, {116, 111, 126});
    drawText({-58, 71.5}, marking, 6.0, {199, 176, 155});
    drawBeam({44, 84}, {44, 105}, 3.5, ColonyDark);
    drawBeam({44, 105}, {53, 110}, 2.1, ColonySteel);
    drawColonyLamp({43, 57}, true, time);
}

// OBJ-015
void drawHabitat(double time) {
    drawForm(ColonyDark, {0, 28}, {-70, -16},
             {{{-72, 25}, {-56, 46}}, {{-37, 72}, {0, 73}}, {{37, 73}, {58, 48}},
              {{72, 26}, {70, 15}}, {{71, -2}, {70, -16}}, {{0, -20}, {-70, -16}}});
    drawForm({128, 119, 132}, {0, 29}, {-64, 9},
             {{{-67, 27}, {-51, 45}}, {{-34, 66}, {0, 68}}, {{37, 68}, {52, 46}},
              {{66, 31}, {64, 10}}, {{1, 0}, {-64, 9}}});
    drawForm(ColonyEdge, {0, 46}, {-53, 44},
             {{{-35, 68}, {0, 68}}, {{34, 68}, {48, 51}}, {{11, 59}, {-25, 52}}, {{-39, 50}, {-53, 44}}});
    drawPolygon(ColonyRust, {{-59, 12}, {-64, 22}, {-51, 32}, {-49, 22}, {-38, 19}, {-43, 12}});
    for (double x : {-47.0, 45.0}) {
        drawBeam({x, 7}, {x * 0.89, 49}, 3.4, ColonySteel);
        drawBeam({x + 1.5, 13}, {x * 0.89 + 1.5, 49}, 0.95, ColonyEdge);
    }
    drawBrokenPane(-30, 32, 58, 16, true);
    drawMetal({-11, 1, 12, 26}, ColonyDark, {98, 99, 123});
    drawBeam({-60, 9}, {-13, 9}, 2.6, ColonyRust);
    drawBeam({16, 9}, {60, 11}, 2.6, ColonyRust);
    drawColonyLamp({17, 25}, false, time);
}

// OBJ-016
void drawObservationTower(double time) {
    for (int side : {-1, 1}) {
        drawBeam({side * 42.0, -24}, {side * 19.0, 116}, 7, ColonyDark);
        drawBeam({side * 42.0 - 2, -21}, {side * 19.0 - 2, 115}, 1.7, ColonyEdge);
    }
    for (int level = 0; level < 4; ++level) {
        const double y = 6 + level * 24;
        const double base = 36 - level * 4.0;
        const double side = level % 2 == 0 ? -1.0 : 1.0;
        drawBeam({-base, y}, {base, y}, 3.9, ColonySteel);
        drawBeam({side * base, y}, {-side * (base - 4), y + 24}, 2.8, ColonyRust);
    }
    drawFacet(ColonyDark, ColonySteel, {{-43, 103}, {38, 103}, {47, 134}, {33, 145}, {-33, 145}, {-45, 134}});
    drawBeam({-45, 135}, {46, 135}, 3.4, ColonyEdge);
    drawBrokenPane(-37, 117, 73, 15, false);
    drawBeam({-44, 110}, {39, 110}, 2.6, ColonyRust);
    drawBeam({-22, 145}, {-27, 174}, 2.8, ColonySteel);
    drawBeam({-37, 164}, {-20, 170}, 2, ColonyEdge);
    drawColonyLamp({33, 139}, true, time);
}

// OBJ-017
void drawStorageContainer(const char* marking) {
    drawFacet(ColonyDark, ColonyEdge, {{-43, -12}, {40, -12}, {47, 34}, {37, 46}, {-31, 46}, {-43, 34}});
    drawMetal({-39, -11, 33, 34}, {100, 62, 72}, {160, 106, 93});
    drawFacet({63, 52, 72}, {134, 91, 89}, {{33, -11}, {45, 1}, {47, 34}, {35, 36}});
    for (int x = -34; x < 35; x += 8) {
        const double top = 30 - (x % 3 + 2);
        drawMetal({double(x), 2, x + 2.2, top}, {114, 67, 75}, {188, 128, 104});
    }
    drawPolygon({102, 64, 76}, {{-38, 1}, {-21, 13}, {-13, 5}, {1, 8}, {19, -4}, {-38, -11}});
    drawMetal({-31, 17, 20, 28}, {90, 66, 78}, {136, 96, 93});
    drawText({-28, 19}, marking, 5.6, {200, 157, 133});
}

// OBJ-018, ANM-036
void drawDamagedDish(double time) {
    drawBeam({-5, 1}, {-2, 71}, 9, ColonyDark);
    drawBeam({-27, -7}, {-2, 65}, 4.4, ColonyRust);
    drawBeam({26, -6}, {-2, 65}, 4.2, ColonySteel);
    drawBeam({-15, 29}, {13, 29}, 3.0, ColonyDark);
    drawMetal({-14, 51, 11, 72}, ColonyRust, ColonyEdge);
    glPushMatrix();
    glTranslated(-1, 85, 0);
    const double turn = std::sin(time * 0.28);
    glRotated(-24 + turn * 12, 0, 0, 1);
    glScaled(0.77 + 0.19 * turn, 1.0, 1);
    drawForm(ColonyDark, {-6, -6}, {-66, 11},
             {{{-51, -19}, {-28, -32}}, {{16, -49}, {58, -4}}, {{49, -5}, {42, -2}},
              {{20, -18}, {1, -16}}, {{-42, -11}, {-66, 11}}});
    drawForm({134, 122, 136}, {-11, -8}, {-63, 12},
             {{{-33, -12}, {-1, -14}}, {{14, -17}, {39, -5}}, {{51, 0}, {58, -3}},
              {{34, -33}, {6, -34}}, {{-31, -35}, {-63, 12}}});
    drawForm(ColonyEdge, {-27, -10}, {-63, 12},
             {{{-36, -6}, {-13, -9}}, {{11, -12}, {21, -9}}, {{0, -17}, {-17, -15}}, {{-47, -10}, {-63, 12}}});
    drawBeam({-61, 9}, {-15, 26}, 2.0, ColonySteel);
    drawBeam({-5, -14}, {-15, 26}, 3.4, ColonyDark);
    drawBeam({-15, 26}, {-12, 35}, 3.6, ColonyEdge);
    drawBeam({44, -8}, {36, -16}, 1.8, ColonyRust);
    glPopMatrix();
    drawColonyLamp({11, 60}, false, time + 1.2);
}

// OBJ-019
void drawDamagedArray() {
    drawBeam({-49, -17}, {-32, 34}, 5, ColonyDark);
    drawBeam({26, -14}, {9, 35}, 5, ColonyDark);
    drawBeam({-41, 17}, {18, 17}, 2.6, ColonyRust);
    glPushMatrix();
    glTranslated(-7, 40, 0);
    glRotated(-16, 0, 0, 1);
    drawPolygon(ColonyDark, {{-61, -15}, {51, -15}, {60, -2}, {47, 2}, {53, 6}, {45, 16}, {-62, 16}});
    for (int i = 0; i < 8; ++i) {
        const double x = -57 + i * 14;
        const double top = i == 7 ? -1.0 : 12.0;
        drawMetal({x, -11, x + 11, top}, {57, 68, 109}, {110, 128, 161});
        drawBeam({x, -3}, {x + 11, -3}, 0.75, {148, 143, 162});
        if (i != 7) {
            drawBeam({x, 4.5}, {x + 11, 4.5}, 0.75, {166, 156, 170});
        }
    }
    drawBeam({-61, 15}, {47, 15}, 1.4, ColonyEdge);
    drawBeam({24, 12}, {19, 3}, 1.1, ColonyDark);
    drawBeam({19, 3}, {32, -10}, 1.2, ColonyDark);
    drawBeam({19, 3}, {5, -2}, 0.9, ColonyDark);
    glPopMatrix();
}

// OBJ-020, ANM-037
void drawBrokenAntenna(double time) {
    drawBeam({-14, -18}, {4, 67}, 5, ColonyDark);
    drawBeam({-9, -13}, {6, 66}, 1.8, ColonyEdge);
    drawBeam({4, 67}, {17, 89}, 3.6, ColonySteel);
    drawBeam({17, 89}, {33, 82}, 2.2, ColonyRust);
    drawBeam({0, 76}, {26, 77}, 2.4, ColonySteel);
    drawBeam({-4, 56}, {22, 61}, 2.0, ColonySteel);
    drawBeam({-2, 48}, {15, 19}, 1.2, ColonyDark);
    drawColonyLamp({32, 82}, true, time);
    const double cycle = std::fmod(time + 1.1, 6.3);
    if (cycle < 0.36) {
        const double end = cycle / 0.36;
        const Color spark = withOpacity({225, 206, 151}, std::sin(end * FullTurn / 2) * (0.6 + 0.35 * sceneLight.night));
        glEnable(GL_BLEND);
        for (int i = 0; i < 3; ++i) {
            const Point tip = {33 + end * (9 + i * 4), 82 + end * (16 - i * 6) - 12 * end * end};
            drawBeam({tip.x - 4.0, tip.y + 3.5 - i * 2}, tip, 1.1, spark);
        }
        glDisable(GL_BLEND);
    }
}

// OBJ-021, ANM-038
void drawMissionFlag(double time) {
    const double wave = 2.6 * std::sin(time * 1.7);
    drawBeam({-11, -13}, {0, 67}, 2.8, ColonySteel);
    drawForm({142, 82, 87}, {14, 52}, {-0.2, 65},
             {{{12, 69}, {23, 64 + wave}}, {{31, 59 + wave}, {42, 62 + wave}},
              {{36, 55 + wave}, {31, 52 + wave}}, {{30, 49 + wave}, {35, 46 + wave}},
              {{16, 43}, {-3, 45}}, {{-1, 56}, {-0.2, 65}}});
    drawDisk({13, 55}, 3.1, {194, 156, 140}, {173, 135, 129});
}

// OBJ-022
void drawBuriedEquipment() {
    drawFacet(ColonyDark, ColonySteel, {{-54, -17}, {-51, 2}, {-32, 19}, {-5, 23}, {22, 15}, {47, -8}, {44, -18}});
    drawFacet(ColonyRust, ColonyEdge, {{-48, 0}, {-32, 17}, {-12, 19}, {-10, 8}, {-31, 3}});
    drawEllipse({11, 9}, 13, 10, {61, 58, 83}, {145, 130, 135});
    drawEllipse({12, 9}, 7, 6, ColonyDark, {107, 101, 117});
    drawBeam({24, 12}, {39, 2}, 3.3, ColonyDark);
    drawBeam({-21, 18}, {-15, 31}, 3.1, ColonySteel);
    drawBeam({-15, 31}, {-7, 32}, 2.0, ColonyRust);
}

// OBJ-013
void drawColonyProp(Mars::Structure kind, const char* marking, double time) {
    switch (kind) {
        case Mars::Structure::Lab: drawResearchLab(marking, time); break;
        case Mars::Structure::Habitat: drawHabitat(time); break;
        case Mars::Structure::Tower: drawObservationTower(time); break;
        case Mars::Structure::Container: drawStorageContainer(marking); break;
        case Mars::Structure::Dish: drawDamagedDish(time); break;
        case Mars::Structure::Array: drawDamagedArray(); break;
        case Mars::Structure::Antenna: drawBrokenAntenna(time); break;
        case Mars::Structure::Flag: drawMissionFlag(time); break;
        case Mars::Structure::Wreck: drawBuriedEquipment(); break;
    }
}

// OBJ-024, ANM-040
void drawColonyDust(double center, double time) {
    const Color dustColor = mixColor({244, 144, 93}, {163, 143, 207}, sceneLight.night);
    glEnable(GL_BLEND);
    for (int i = 0; i < 8; ++i) {
        const double progress = std::fmod(time * (0.08 + (i % 3) * 0.016) + i * 0.137, 1.0);
        const double x = center - 243 + 57 * i + 99 * progress;
        const double y = terrainY(x) + 11 + 20 * std::sin(progress * FullTurn / 2) + (i % 3) * 4;
        drawEllipse({x, y}, 12 + (i % 3) * 7, 2 + i % 3,
                    withOpacity(dustColor, 0.24 * std::sin(progress * FullTurn / 2)), withOpacity(dustColor, 0));
    }
    glDisable(GL_BLEND);
}

// OBJ-013, ANM-035
void drawColonies(double viewX) {
    constexpr double backdropReach = 420.0;
    constexpr int planCount = sizeof(Mars::ColonyPlans) / sizeof(*Mars::ColonyPlans);
    const int first = std::max(0, int(std::ceil((viewX - backdropReach - Mars::FirstColony) / Mars::ColonySpacing)));
    const int last = int(std::floor((viewX + SceneWidth + backdropReach - Mars::FirstColony) / Mars::ColonySpacing));
    for (int index = first; index <= last; ++index) {
        const double center = colonyCenter(index);
        const int plan = index % planCount;
        const unsigned layoutSeed = unsigned(index / planCount) * 2654435761u;
        const double direction = (layoutSeed >> 31) == 0 ? 1.0 : -1.0;
        double time = arcadeTime + index * 0.73 - 0.56;
        for (const auto& prop : Mars::ColonyPlans[plan]) {
            time += 0.56;
            const double x = center + direction * prop.offset * (0.91 + 0.03 * ((layoutSeed >> 18) % 8));
            if (x + 130 < viewX || x - 130 > viewX + SceneWidth) {
                continue;
            }
            glPushMatrix();
            glTranslated(x, terrainY(x) - 14, 0);
            glScaled(prop.scale, prop.scale, 1);
            sceneTint = mixColor(sceneLight.ridgeTint, {158, 184, 251}, sceneLight.night);
            drawColonyProp(prop.kind, Mars::StationMarks[plan], time);
            sceneTint = Untinted;
            glPopMatrix();
        }
        drawColonyDust(center, arcadeTime + index * 0.73);
    }
}
