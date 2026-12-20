// OBJ-036, ANM-027
void drawContactShadow(double roverWorldX, double clearance = 0.0, double tireRadius = wheelRadius) {
    const double radius = HalfAxle + tireRadius + 19 + 19 * sceneLight.night + std::min(30.0, clearance * 0.13);
    const double strength = (138.0 - 43.0 * sceneLight.night) / (1.0 + clearance / 44.0);
    const double offset = (SceneWidth / 2.0 - sceneLight.sun.x) * (1 - sceneLight.night) * (0.024 + clearance * 0.00065);
    const Color shadow = mixColor({76, 24, 40}, {24, 22, 59}, sceneLight.night);
    glEnable(GL_BLEND);
    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= 40; ++i) {
        const double t = i / 20.0 - 1;
        const double fade = 1 - t * t;
        const double x = roverWorldX + offset + radius * t;
        const double y = trackSurfaceY(x) - 0.65;
        setColor(withOpacity(shadow, strength * fade / 255.0));
        glVertex2d(x, y);
        setColor(withOpacity(shadow, 0));
        glVertex2d(x, y - 12 * fade);
    }
    glEnd();
    glDisable(GL_BLEND);
}

// OBJ-034, ANM-026
void drawHeadlights(Point position, double pitch) {
    if (sceneLight.lamps < 0.01) {
        return;
    }
    constexpr double range = 260.0;
    constexpr double aim = -0.24;
    constexpr Color beam = {226, 228, 255};
    const double cosine = std::cos(pitch), sine = std::sin(pitch);
    const double lampY = FrontLamp.y;
    const Point source = {position.x + FrontLamp.x * cosine - lampY * sine,
                          position.y + FrontLamp.x * sine + lampY * cosine};
    const Point direction = {cosine - aim * sine, sine + aim * cosine};
    glEnable(GL_BLEND);
    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= 48; ++i) {
        const double x = source.x - 22 + (range + 43) * i / 48.0;
        const double y = trackSurfaceY(x) - 0.7;
        const double dx = x - source.x, dy = y - source.y;
        const double along = (dx * direction.x + dy * direction.y) / (1 + aim * aim);
        const double offAxis = std::abs(dy * direction.x - dx * direction.y);
        const double spread = 11 + 0.26 * std::max(0.0, along);
        const double fade = smoothRange(along, 0, 53) * (1 - smoothRange(along, range * 0.59, range))
                            * (1 - smoothRange(offAxis, spread * 0.28, spread));
        setColor(withOpacity(beam, sceneLight.lamps * 0.63 * fade));
        glVertex2d(x, y);
        setColor(withOpacity(beam, 0));
        glVertex2d(x, y - 5 - 15 * fade);
    }
    glEnd();

    glPushMatrix();
    glTranslated(source.x, source.y, 0);
    glRotated(pitch * DegreesPerRadian, 0, 0, 1);
    for (int side : {-1, 1}) {
        glBegin(GL_QUAD_STRIP);
        for (int i = 0; i <= 12; ++i) {
            const double t = i / 12.0;
            const double x = range * t, y = aim * x;
            const double strength = (1 - t) * (0.50 + 0.50 * (1 - t));
            setColor(withOpacity(beam, 0.46 * strength * sceneLight.lamps));
            glVertex2d(x, y);
            setColor(withOpacity(beam, 0));
            glVertex2d(x, y + side * (4 + 55 * t));
        }
        glEnd();
    }
    glPopMatrix();
    glDisable(GL_BLEND);
}

// OBJ-026, OBJ-027, ANM-020
void tireVertex(Point hub, Point vertex, double deflection, double radius) {
    if (deflection > 0.0 && vertex.y < -0.63 * radius) {
        const double patch = smoothRange(-vertex.y, radius * 0.63, radius);
        vertex.y = std::max(vertex.y - deflection * patch, trackSurfaceY(hub.x + vertex.x) - hub.y + 0.04);
    }
    glVertex2d(vertex.x, vertex.y);
}

// OBJ-026, OBJ-027, ANM-021
void drawWheel(const SuspensionWheel& wheel, double rotation) {
    constexpr Point center = {0, 0};
    constexpr int treadCount = 20;
    const double radius = wheel.radius, scale = radius / WheelRadius;
    const double treadTop = radius - 0.8 * scale;
    const double treadBase = radius - 5.0 * scale;
    const double deflection = tireDeflection(wheel);

    glPushMatrix();
    glTranslated(wheel.center.x, wheel.center.y, 0);
    if (deflection > 0.0) {
        constexpr int samples = 72;
        constexpr Color rubberEdge = {25, 22, 32};
        const double feather = multisampling ? 0.0 : std::min(radius * 0.4, 0.9 * SceneWidth / viewportWidth);
        const double inner = radius - feather;
        const auto vertex = [&](int i, double radius) {
            const double angle = FullTurn * i / samples;
            tireVertex(wheel.center, {radius * std::cos(angle), radius * std::sin(angle)}, deflection, wheel.radius);
        };
        glBegin(GL_TRIANGLE_FAN);
        setColor({64, 59, 73});
        glVertex2d(0, 0);
        setColor(rubberEdge);
        for (int i = 0; i <= samples; ++i) {
            vertex(i, inner);
        }
        glEnd();
        if (feather > 0.0) {
            glEnable(GL_BLEND);
            glBegin(GL_QUAD_STRIP);
            for (int i = 0; i <= samples; ++i) {
                setColor(rubberEdge);
                vertex(i, inner);
                setColor(withOpacity(rubberEdge, 0.0));
                vertex(i, radius);
            }
            glEnd();
            glDisable(GL_BLEND);
        }
    } else {
        drawDisk(center, radius, {64, 59, 73}, {25, 22, 32});
    }
    for (int i = 0; i < treadCount; ++i) {
        const double direction = i % 2 == 0 ? 1.0 : -1.0;
        const double angle = rotation + FullTurn * i / treadCount;
        const double cosine = std::cos(angle), sine = std::sin(angle);
        const Point tread[] = {{-2.5 * direction * scale, treadBase}, {-0.4 * direction * scale, treadTop},
                               {2.7 * direction * scale, treadTop}, {1.1 * direction * scale, treadBase}};
        glBegin(GL_QUADS);
        for (Point p : tread) {
            setColor(p.y == treadTop ? Color{115, 105, 112} : Color{52, 48, 60});
            tireVertex(wheel.center, {p.x * cosine - p.y * sine, p.x * sine + p.y * cosine}, deflection, radius);
        }
        glEnd();
    }
    glRotated(rotation * DegreesPerRadian, 0, 0, 1);
    glScaled(scale, scale, 1);
    drawDisk(center, WheelRadius * 0.76, {99, 95, 109}, {43, 40, 55});
    drawDisk(center, WheelRadius * 0.67, {56, 60, 77}, {79, 80, 93});
    drawDisk(center, WheelRadius * 0.59, {231, 232, 230}, {127, 140, 158});
    drawDisk(center, WheelRadius * 0.53, {110, 115, 136}, {42, 46, 62});
    for (int spoke = 0; spoke < 6; ++spoke) {
        drawFacet({114, 126, 147}, {216, 223, 223}, {{-2.5, 3.4}, {-3.0, 9.1}, {-0.3, 12.3}, {2.8, 6.1}});
        drawPolygon({88, 99, 122}, {{-2.5, 3.4}, {-0.3, 12.3}, {2.8, 6.1}});
        drawDisk({0, 8.6}, 0.9, {239, 237, 224}, {136, 148, 168});
        glRotated(60, 0, 0, 1);
    }
    drawDisk(center, 5.8, {169, 167, 179}, {62, 61, 78});
    drawDisk(center, 3.0, {255, 221, 153}, {215, 89, 49});
    drawDisk({0, 14}, 0.9, LightGold, RoverOrange);
    glPopMatrix();
}

// OBJ-072
void drawRocketEngines() {
    for (Point nozzle : ThrusterNozzles) {
        const double x = nozzle.x;
        drawFacet({28, 31, 47}, {126, 146, 163},
                  {{x - 8, -2}, {x - 6, 10}, {x + 6, 10}, {x + 8, -2}});
        drawMetal({x - 6, 1, x + 6, 4}, {126, 66, 48}, {249, 161, 91});
        drawFacet({52, 57, 79}, {183, 202, 211},
                  {{x - 8, -6}, {x - 5, -1}, {x + 5, -1}, {x + 8, -6}});
        drawEllipse({x, -5}, 6, 1.2, {123, 154, 177}, {28, 29, 44});
    }
}

// OBJ-073, ANM-090
void drawRocketFlames(double intensity) {
    if (intensity <= 0.0) {
        return;
    }
    glEnable(GL_BLEND);
    for (Point nozzle : ThrusterNozzles) {
        const double length = intensity * (47.0 + 3.0 * std::sin(arcadeTime * 25 + nozzle.x * 0.12));
        const double x = nozzle.x, y = nozzle.y;
        drawEllipse({x, y - length * 0.37}, 14, length * 0.60,
                    withOpacity({107, 188, 255, 115}, intensity), {67, 118, 255, 0});
        drawFacet({61, 119, 247, 12}, withOpacity({143, 225, 255, 231}, std::min(1.0, intensity * 2.0)),
                  {{x, y - length}, {x - 9, y - length * 0.26}, {x - 5, y},
                   {x + 5, y}, {x + 9, y - length * 0.26}});
        drawFacet({116, 209, 255, 33}, withOpacity({248, 253, 255, 251}, std::min(1.0, intensity * 2.0)),
                  {{x, y - length * 0.67}, {x - 4, y - length * 0.20}, {x - 3, y}, {x + 3, y}, {x + 4, y - length * 0.20}});
    }
    glDisable(GL_BLEND);
}

// OBJ-032, OBJ-033, ANM-022
void drawDriver(Point motion, Point fabric) {
    constexpr Color line = {42, 36, 53};
    constexpr Color navy = {37, 53, 86};
    constexpr Color band = {34, 78, 146};
    constexpr Color peach = {255, 208, 165};
    constexpr Color peachShade = {205, 133, 112};
    constexpr Color cloak = {255, 247, 224};
    constexpr Color trim = {190, 54, 64};
    glPushMatrix();
    glTranslated(-1, -19, 0);
    glScaled(1.41, 1.41, 1);

    drawForm({42, 46, 63}, {-23, 53}, {-33, 43},
             {{{-34, 62}, {-33, 69}}, {{-31, 75}, {-25, 73}},
              {{-21, 64}, {-15, 46}}, {{-22, 43}, {-33, 43}}});
    drawEllipse({30, 54}, 3.9, 6.6, {45, 50, 69}, {26, 26, 40});
    drawEllipse({30, 54}, 2.1, 4.4, {108, 128, 155}, {64, 72, 98});
    glTranslated(motion.x * 0.40, motion.y * 0.44, 0);
    glTranslated(-11, 43, 0);
    glRotated(-motion.x * 0.42, 0, 0, 1);
    glTranslated(11, -43, 0);
    drawForm(line, {-6, 54}, {-22, 41},
             {{{-21, 63}, {-13, 68}}, {{-4, 72}, {6, 63}},
              {{12, 57}, {16, 44}}, {{0, 39}, {-22, 41}}});
    drawFacet({29, 39, 63}, navy, {{-18, 43}, {-13, 64}, {-3, 69}, {7, 62}, {15, 45}});
    drawForm(cloak, {-12, 53}, {-21, 42},
             {{{-18 + fabric.x * 0.72, 63 + fabric.y * 0.65}, {-12, 66}}, {{-7, 60}, {-5, 56}},
              {{-6, 46}, {-3, 42}}, {{-12, 40}, {-21, 42}}});
    drawFacet({161, 159, 174}, {242, 229, 214}, {{-20, 42}, {-16, 57}, {-12, 60}, {-7, 42}});
    drawBeam({-19, 44}, {-16, 52}, 1.45, trim);
    drawBeam({-16, 55}, {-14, 61}, 1.35, {218, 73, 65});

    drawDisk({28.0, 55.8}, 2.8, peach, peachShade);
    drawForm({106, 99, 119}, {10, 54}, {-9, 51},
             {{{-8, 60}, {-3, 60}}, {{5, 62}, {11, 57}}, {{20, 58}, {25, 55}},
              {{26, 52}, {23, 50}}, {{6, 49}, {-9, 51}}});
    drawForm(cloak, {8, 54}, {-8, 52},
             {{{-6, 59}, {-2, 59}}, {{6, 59}, {10, 56}}, {{19, 57}, {24, 54}},
              {{25, 53}, {23, 51}}, {{6, 50}, {-8, 52}}});
    drawBeam({20, 51.4}, {21.5, 55}, 1.7, trim);
    drawEllipse({26, 53.4}, 3.2, 2.55, peach, peachShade);

    glPushMatrix();
    glTranslated(-5, 65, 0);
    glRotated(-motion.x * 0.75 + motion.y * 0.33, 0, 0, 1);
    glTranslated(5, -65, 0);
    drawForm(line, {0, 75}, {-13, 84},
             {{{-10, 91}, {2, 92}}, {{15, 91}, {17, 81}}, {{18, 76}, {17, 74}},
              {{19, 72}, {21, 71}}, {{21, 69}, {17, 68}}, {{16, 62}, {9, 60}},
              {{3, 58}, {-5, 63}}, {{-14, 67}, {-13, 84}}});
    drawForm(peach, {1, 76}, {-11, 83},
             {{{-9, 89}, {2, 90}}, {{14, 90}, {15.5, 81}}, {{16.4, 76}, {15.7, 74}},
              {{17, 71.3}, {19.4, 71}}, {{19.4, 70}, {16, 68.4}}, {{15, 63}, {9, 61.8}},
              {{3, 59.4}, {-4, 64}}, {{-12, 68}, {-11, 83}}});
    drawForm(peachShade, {1, 66}, {-9, 72},
             {{{-9, 68}, {-8, 66}}, {{-2, 62}, {5, 61}}, {{11, 61}, {15, 65}},
              {{9, 64}, {4, 65}}, {{-3, 67}, {-9, 72}}});
    drawEllipse({-6.9, 73}, 3.4, 4.2, peach, peachShade);
    drawBeam({-7.4, 74.8}, {-5.4, 72.6}, 0.7, {177, 101, 93});
    drawBeam({12.6, 66.4}, {16, 67.0}, 0.9, {111, 66, 68});
    drawBeam({16.1, 71.1}, {17.5, 70.8}, 0.63, {205, 133, 112});
    drawForm(line, {11, 75.2}, {6.2, 76.5},
             {{{12.1, 78}, {16.0, 76.1}}, {{14.4, 73.1}, {9.5, 74}}, {{7.5, 74.6}, {6.2, 76.5}}});
    drawForm({255, 242, 224}, {11.2, 75.5}, {7.8, 76},
             {{{12.5, 77.1}, {14.8, 76}}, {{13.7, 74.2}, {9.9, 74.6}}, {{8.6, 75.1}, {7.8, 76}}});
    drawEllipse({12.8, 75.65}, 1.28, 1.47, {65, 144, 194}, {29, 66, 115});
    drawDisk({12.9, 75.78}, 0.68, line, line);
    drawDisk({13.23, 76.18}, 0.33, cloak, cloak);
    drawBeam({7.6, 78.2}, {14.8, 79.1}, 1.17, {142, 87, 50});

    drawPolygon({20, 43, 84}, {{-11, 82}, {-34 + fabric.x, 82 + fabric.y}, {-29, 77 + fabric.y * 0.6}, {-14, 76}});
    drawPolygon(band, {{-13, 80}, {-25, 76}, {-31 + fabric.x, 70 + fabric.y * 0.9}, {-20, 73}});
    drawForm({143, 76, 32}, {-2, 92}, {-18, 79},
             {{{-23, 87}, {-16, 97}}, {{-11, 103}, {2, 102}}, {{12, 102}, {17, 91}},
              {{16, 84}, {10, 82}}, {{-7, 82}, {-18, 79}}});
    constexpr struct HairLock { Point left, tip, right; } locks[] = {
        {{-17, 82}, {-28, 91}, {-14, 91}}, {{-15, 86}, {-21, 101}, {-7, 95}},
        {{-10, 91}, {-12, 108}, {1, 96}}, {{-3, 92}, {3, 110}, {9, 95}},
        {{4, 90}, {16, 106}, {15, 91}}, {{10, 87}, {23, 100}, {16, 85}}
    };
    for (const HairLock& lock : locks) {
        const double flex = std::clamp((lock.tip.y - lock.left.y) / 20.0, 0.0, 1.0);
        const Point tip = {lock.tip.x + fabric.x * flex, lock.tip.y + fabric.y * flex * 0.36};
        drawFacet({222, 146, 44}, {255, 235, 130}, {lock.left, tip, lock.right});
        const Point streak = {(lock.left.x + lock.right.x) / 2, (lock.left.y + lock.right.y) / 2};
        drawPolygon({255, 223, 104}, {tip, streak, lock.left});
    }
    drawFacet({223, 141, 43}, {255, 228, 117}, {{-15, 81}, {-17, 92}, {-7, 98}, {6, 99}, {16, 91}, {14, 84}});
    drawFacet({24, 58, 114}, {67, 132, 190}, {{-13, 78.5}, {-12, 85.1}, {15, 84.4}, {16.2, 79.4}});
    drawFacet({103, 128, 155}, {236, 244, 231}, {{2.3, 79.9}, {2.0, 84.9}, {14.9, 84.2}, {15.5, 79.8}});
    drawBeam({6.0, 82}, {11.5, 82.2}, 0.8, {103, 124, 152});
    drawDisk({3.6, 82.4}, 0.52, line, {151, 168, 184});
    drawDisk({13.2, 82.3}, 0.52, line, {151, 168, 184});
    drawFacet({218, 139, 45}, {255, 233, 125}, {{-19, 88}, {-10, 93}, {-6, 86}, {-9, 75}, {-15, 80}});
    drawFacet({191, 115, 38}, {239, 179, 69}, {{-19, 86}, {-13, 84}, {-15, 76}, {-18, 73}});
    glPopMatrix();

    drawPolygon({188, 181, 184}, {{-11, 58}, {-12, 66}, {-7, 69}, {5, 61}, {3, 58}});
    drawPolygon(cloak, {{-10, 59}, {-11, 66}, {-7, 68}, {3, 61}});
    drawBeam({-10.5, 66}, {-7, 67.5}, 1.25, trim);
    glPopMatrix();
}

// OBJ-030
void drawSolarPanel() {
    drawFacet({26, 26, 43}, {57, 68, 95}, {{-100, 50}, {-87, 68}, {-40, 73}, {-39, 54}});
    drawFacet({86, 112, 139}, {219, 224, 223}, {{-97, 52}, {-86, 66}, {-42, 71}, {-41, 56}});
    drawFacet({25, 52, 85}, {55, 106, 146}, {{-92, 54}, {-85, 64}, {-44, 69}, {-43, 57}});
    drawFacet({37, 68, 103}, {105, 145, 171}, {{-92, 54}, {-85, 64}, {-44, 69}, {-58, 58}});
    for (int i = 1; i <= 4; ++i) {
        const double s = i / 5.0;
        drawBeam({-92 + 49 * s, 54 + 3 * s}, {-85 + 41 * s, 64 + 5 * s}, 0.8, {140, 181, 194});
    }
    drawBeam({-88.5, 59}, {-43.5, 63}, 0.8, {141, 187, 195});
}

// OBJ-029, ANM-025
void drawShock(Point top, Point lower) {
    const Point delta = {lower.x - top.x, lower.y - top.y};
    const double length = std::hypot(delta.x, delta.y);
    const Point normal = {-delta.y / length, delta.x / length};
    const auto at = [&](double along, double across = 0) {
        return Point{top.x + delta.x * along + normal.x * across, top.y + delta.y * along + normal.y * across};
    };
    drawBeam(top, lower, 6.8, Ink);
    drawBeam(at(0.26), lower, 4.4, {133, 153, 175});
    drawBeam(at(0.41, -1), at(0.94, -1), 1.1, {225, 233, 231});
    drawBeam(at(0.04), at(0.46), 5.8, {73, 74, 92});
    Point previous = at(0.20, -3.8);
    for (int i = 1; i <= 12; ++i) {
        const Point next = at(0.20 + 0.62 * i / 12.0, i % 2 == 0 ? -3.8 : 3.8);
        drawBeam(previous, next, 2.5, {66, 40, 44});
        drawBeam(previous, next, 1.65, i % 2 == 0 ? Color{175, 111, 78} : Color{253, 209, 147});
        previous = next;
    }
    for (double t : {0.16, 0.83}) {
        drawBeam(at(t, -4.3), at(t, 4.3), 3.2, Ink);
        drawBeam(at(t, -3.5), at(t, 3.5), 1.4, {186, 202, 211});
    }
}

// OBJ-028, OBJ-029, ANM-024
void drawSuspension(Point hub, double side) {
    const Point pivot = {side * 16, 7};
    const Point lower = {hub.x * 0.60, hub.y - 13};
    const Point top = {side * 26, 12};
    drawBeam(pivot, lower, 7.0, Ink);
    drawBeam(lower, hub, 7.0, Ink);
    drawBeam(pivot, lower, 3.8, {101, 119, 144});
    drawBeam(lower, hub, 3.8, {101, 119, 144});
    drawBeam({side * 26, 15}, hub, 2.7, {100, 100, 122});
    drawShock(top, lower);
    for (Point mount : {top, lower, pivot}) {
        drawDisk(mount, 3.3, {195, 207, 218}, {58, 57, 76});
        drawDisk(mount, 1.3, {143, 154, 166}, {63, 69, 91});
    }
}

// OBJ-025, OBJ-026, OBJ-027, OBJ-028, OBJ-030, OBJ-031, OBJ-032, OBJ-034, OBJ-035, ANM-023
void drawRover(const ChassisPose& pose, const SuspensionWheel (&axles)[2], double rotation,
               Point driverMotion = {}, Point fabric = {}, double brake = 0.0, double rocket = 0.0) {
    constexpr Color graphite = {29, 30, 43};
    constexpr Color chrome = {211, 221, 228};
    constexpr Color enamel = {255, 247, 225};
    constexpr Color orange = {248, 127, 52};
    sceneTint = sceneLight.roverTint;
    glPushMatrix();
    glTranslated(pose.position.x, pose.position.y, 0);
    glRotated(pose.pitch * DegreesPerRadian, 0, 0, 1);

    sceneTint = Untinted;
    drawRocketFlames(rocket);
    sceneTint = sceneLight.roverTint;
    const double cosine = std::cos(pose.pitch), sine = std::sin(pose.pitch);
    for (int i = 0; i < 2; ++i) {
        const double x = axles[i].center.x - pose.position.x, y = axles[i].center.y - pose.position.y;
        drawSuspension({x * cosine + y * sine, y * cosine - x * sine}, i == 0 ? -1.0 : 1.0);
    }
    drawRocketEngines();
    drawFacet({24, 25, 38}, {80, 84, 105}, {{-104, 20}, {-100, 39}, {-85, 50},
              {59, 54}, {87, 46}, {104, 32}, {105, 20}, {91, 11}, {-85, 11}});
    drawFacet({50, 56, 73}, {127, 139, 153}, {{-53, 15}, {-47, 25}, {51, 26}, {44, 13}, {27, 7}, {-37, 7}});
    drawBeam({-33, 9}, {34, 9}, 1.2, {169, 179, 188});
    drawDisk({-37, 13}, 2.1, chrome, {87, 97, 116});
    drawDisk({40, 14}, 2.1, chrome, {87, 97, 116});

    drawBeam({-76, 61}, {-83, 106}, 4.0, graphite);
    drawBeam({-76.6, 60}, {-84, 106}, 1.5, chrome);
    drawDisk({-83.8, 105.8}, 2.35, {255, 213, 128}, {219, 123, 67});
    drawSolarPanel();

    drawBeam({-49, 47}, {-29, 124}, 10, graphite);
    drawForm({66, 78, 103}, {-1, 126}, {-35, 119},
             {{{-31, 128}, {-20, 131}}, {{4, 134}, {22, 131}}, {{31, 129}, {37, 122}},
              {{13, 125}, {-16, 123}}, {{-26, 122}, {-35, 119}}});
    drawBeam({-50, 53}, {-34, 116}, 1.7, chrome);
    drawBeam({-24, 131}, {20, 131.5}, 1.6, {243, 234, 217});

    glEnable(GL_BLEND);
    drawFacet({43, 105, 143, 105}, {177, 217, 225, 116}, {{39, 47}, {46, 82}, {54, 89}, {72, 50}});
    drawPolygon({225, 240, 231, 96}, {{47, 82}, {53, 85}, {65, 60}, {61, 61}});
    glDisable(GL_BLEND);
    drawBeam({54, 89}, {72, 50}, 4.1, {68, 91, 119});
    drawBeam({54.3, 88}, {71, 51}, 1.3, {177, 217, 228});
    drawDriver(driverMotion, fabric);

    drawFacet({157, 164, 176}, enamel, {{-103, 25}, {-100, 37}, {-84, 49}, {-46, 52},
               {-39, 44}, {-49, 31}, {-79, 24}});
    drawFacet({164, 55, 44}, orange, {{-99, 28}, {-93, 36}, {-47, 45}, {-50, 37}, {-83, 29}});
    drawBeam({-84, 48}, {-47, 51}, 1.45, {255, 249, 231});
    drawFacet({103, 35, 45}, {236, 97, 79}, {{-103, 26}, {-101, 34}, {-96, 36}, {-96, 28}});
    drawPolygon({255, 157, 116}, {{-102.5, 30}, {-101, 33}, {-96.5, 34.5}, {-97, 31.5}});

    drawFacet({43, 40, 57}, {92, 91, 105}, {{-47, 24}, {-38, 49}, {37, 50}, {48, 35}, {36, 14}, {-34, 14}});
    drawFacet({163, 171, 183}, enamel, {{-42, 25}, {-34, 46}, {36, 47}, {44, 35}, {33, 20}, {-33, 20}});
    drawFacet({174, 66, 49}, orange, {{-36, 34}, {-33, 41}, {31, 42}, {37, 36}});
    drawBeam({-33, 45}, {34, 46}, 1.6, {255, 252, 235});
    drawFacet({109, 119, 140}, {186, 193, 199}, {{-38, 25}, {-29, 28}, {35, 28}, {30, 21}, {-30, 21}});
    for (int i = 0; i < 3; ++i) {
        drawBeam({-24.0 + i * 6, 24.3}, {-21.5 + i * 6, 30.2}, 1.35, {80, 85, 107});
    }
    for (double x : {-28.0, 28.0}) {
        drawDisk({x, 31}, 1.23, {234, 232, 222}, {113, 120, 139});
    }
    drawBeam({-6, 24}, {18, 24}, 0.9, {222, 227, 226});

    drawFacet({22, 24, 37}, {81, 79, 96}, {{39, 31}, {48, 54}, {68, 57}, {92, 46}, {105, 33},
               {105, 21}, {73, 20}});
    drawFacet({153, 163, 179}, enamel, {{44, 32}, {50, 52}, {68, 54}, {89, 45}, {102, 32}, {100, 25}, {73, 24}});
    drawFacet({181, 64, 45}, orange, {{48, 37}, {52, 47}, {68, 49}, {91, 37}, {71, 36}});
    drawBeam({50, 51}, {67, 53}, 1.8, {255, 251, 233});
    drawFacet({54, 51, 67}, {109, 108, 121}, {{83, 45}, {91, 44}, {103, 33}, {104, 27}, {94, 29}});
    drawFacet({211, 165, 107}, {255, 253, 225}, {{86, 44}, {91, 43}, {100, 35}, {96, 34}});
    drawPolygon({255, 218, 157}, {{97, 32}, {102, 33}, {103, 28}, {98, 29}});
    drawBeam({83, 22}, {103, 23}, 2.0, {163, 175, 187});
    sceneTint = Untinted;
    const double lamp = sceneLight.lamps;
    glEnable(GL_BLEND);
    drawEllipse(FrontLamp, 17 + lamp * 12, 8 + lamp * 6,
                withOpacity(mixColor({255, 213, 148}, {211, 232, 255}, lamp), 0.26 + lamp * 0.56), {255, 228, 200, 0});
    drawEllipse(RearLamp, 9 + lamp * 7 + brake * 9, 6 + lamp * 3 + brake * 4,
                withOpacity({255, 74, 53}, std::min(1.0, 0.31 + lamp * 0.43 + brake * 0.55)), {255, 99, 84, 0});
    if (brake > 0.01) {
        drawEllipse({-100, 32}, 5.6, 3.3, withOpacity({255, 179, 131}, brake), {249, 66, 42, 0});
    }
    drawEllipse(FrontLamp, 7, 3.2, withOpacity({246, 249, 255}, lamp), {173, 213, 251, 0});
    drawEllipse({91, 42}, 9, 2.5, withOpacity({202, 226, 255}, lamp * 0.55), {202, 226, 255, 0});
    drawEllipse({-80, 37}, 17, 3, withOpacity({255, 112, 99}, lamp * 0.38), {255, 112, 99, 0});
    glDisable(GL_BLEND);
    glPopMatrix();

    sceneTint = sceneLight.roverTint;
    for (const auto& axle : axles) {
        drawWheel(axle, rotation);
    }
    sceneTint = Untinted;
}

// OBJ-074, ANM-091
void drawExhaust() {
    glEnable(GL_BLEND);
    for (const ExhaustPuff& puff : exhaust) {
        if (puff.life > 0.0) {
            const double opacity = puff.life / ExhaustLifetime;
            const double radius = 3.2 + (1.0 - opacity) * 6.0;
            drawEllipse(puff.position, radius * 0.8, radius,
                        withOpacity({151, 215, 255}, opacity * 0.45), {78, 145, 253, 0});
        }
    }
    glDisable(GL_BLEND);
}

// OBJ-037, ANM-044
void drawNitroTrail() {
    if (boostTime <= 0.0) {
        return;
    }
    const double length = 38 + 8 * std::sin(arcadeTime * 45);
    glPushMatrix();
    glTranslated(chassis.position.x, chassis.position.y, 0);
    glRotated(chassis.pitch * DegreesPerRadian, 0, 0, 1);
    glEnable(GL_BLEND);
    drawEllipse({-96 - length * 0.45, 24}, length * 0.73, 13,
                {99, 162, 249, 134}, {88, 152, 255, 0});
    drawPolygon({107, 184, 255, 198}, {{-89, 28}, {-89, 20}, {-94 - length, 24}, {-101, 26}});
    drawPolygon({219, 250, 255, 199}, {{-89, 26}, {-89, 22}, {-110 - length * 0.20, 24}});
    glDisable(GL_BLEND);
    glPopMatrix();
}
