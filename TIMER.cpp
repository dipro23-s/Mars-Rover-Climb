#include <cstdio>

// ANM-041
void emitDust(const WheelSurface& surface, double scatter, double lift, double strength, double duration) {
    const double normal = std::hypot(1.0, surface.slope);
    const double x = surface.contact.x - 2.0 * surface.slope / normal;
    const double y = std::max(surface.contact.y + 2.0 / normal, trackSurfaceY(x) + 1.0);
    const Point velocity = {(scatter - surface.slope * lift) / normal,
                            (surface.slope * scatter + lift) / normal};
    dust[nextDust] = {{x, y}, velocity, DustLifetime * duration, strength};
    nextDust = (nextDust + 1) % DustLimit;
}

// ANM-042
void updateDust(double dt, double travel, double acceleration, double drive, double braking) {
    for (DustPuff& puff : dust) {
        if (puff.life > 0.0) {
            puff.life -= dt;
            puff.position.x += puff.velocity.x * dt;
            puff.position.y += puff.velocity.y * dt;
        }
    }
    const double speed = std::abs(roverSpeed);
    if ((!wheels[0].contacting && !wheels[1].contacting) || travel == 0.0 || speed < 22.0) {
        dustTravel = 0.0;
        hardBrakeDust = false;
        return;
    }
    const double direction = std::copysign(1.0, travel);
    const double pace = smoothRange(speed, 22, MarsDrive.forwardLimit);
    const double push = smoothRange(direction * acceleration, 30, 250);
    const double grip = std::max(0.15, groundTraction());
    const double demand = std::abs(drive) / MarsDrive.forwardThrust + braking;
    const double slip = smoothRange(demand / grip, 0.70, 1.85);
    const double effort = std::clamp(0.25 * pace + 0.27 * push + 0.25 * slip + 0.65 * braking, 0.0, 1.0);
    if (braking > 0.60 && !hardBrakeDust) {
        hardBrakeDust = true;
        for (const auto& wheel : wheels) {
            if (wheel.contacting) {
                emitDust(wheel.surface, -direction * (42 + 22 * braking), 23 + 14 * braking, 0.78 + 0.22 * braking);
                emitDust(wheel.surface, -direction * 32, 18, 0.66 + 0.23 * braking, 0.90);
            }
        }
    } else if (braking < 0.25) {
        hardBrakeDust = false;
    }

    dustTravel += std::abs(travel) * (0.36 + 1.85 * effort);
    if (dustTravel >= DustSpacing) {
        dustTravel -= DustSpacing;
        const int trailWheel = direction > 0.0 ? 0 : 1;
        int source = (braking > 0.35 || slip > 0.65) && nextDust % 3 == 0 ? 1 - trailWheel : trailWheel;
        if (!wheels[source].contacting) {
            source = 1 - source;
        }
        if (wheels[source].contacting) {
            emitDust(wheels[source].surface, -direction * (22 + 34 * effort),
                     12 + (nextDust % 4) * 3.0 + 15 * effort, 0.33 + 0.67 * effort);
        }
    }
}

// OBJ-038, ANM-043
void drawDust() {
    glEnable(GL_BLEND);
    for (const DustPuff& puff : dust) {
        if (puff.life > 0.0) {
            const double remaining = puff.life / DustLifetime;
            const double spread = (5.5 + 9.5 * (1.0 - remaining)) * (0.72 + 0.43 * puff.strength);
            drawEllipse(puff.position, spread, spread * 0.58,
                        withOpacity(Mars::DustCore, 0.43 * remaining * puff.strength), Mars::DustEdge);
            drawDisk({puff.position.x + 3.5, puff.position.y - 2.0}, 1.2 + remaining,
                     withOpacity(Mars::DustGrain, 0.37 * remaining * puff.strength), Mars::DustEdge);
        }
    }
    glDisable(GL_BLEND);
}

// ANM-092
void updateExhaust(double dt, double intensity) {
    for (ExhaustPuff& puff : exhaust) {
        if (puff.life > 0.0) {
            puff.life = std::max(0.0, puff.life - dt);
            puff.position.x += puff.velocity.x * dt;
            puff.position.y += puff.velocity.y * dt;
            if (puff.position.y < trackSurfaceY(puff.position.x)) puff.life = 0.0;
        }
    }
    if (intensity <= 0.01) {
        exhaustClock = 0.0;
        return;
    }
    exhaustClock += dt;
    const double interval = ExhaustInterval / (0.35 + 0.65 * intensity);
    if (exhaustClock < interval) {
        return;
    }
    exhaustClock -= interval;
    const double cosine = std::cos(chassis.pitch), sine = std::sin(chassis.pitch);
    for (Point nozzle : ThrusterNozzles) {
        const Point origin = {chassis.position.x + nozzle.x * cosine - nozzle.y * sine,
                              chassis.position.y + nozzle.x * sine + nozzle.y * cosine};
        const double scatter = (nextExhaust % 7 - 3) * 8.0;
        const double jet = (95.0 + (nextExhaust % 5) * 9.0) * (0.55 + 0.65 * intensity);
        const Point velocity = {roverSpeed + jet * sine + scatter * cosine,
                                verticalSpeed - jet * cosine + scatter * sine};
        exhaust[nextExhaust] = {origin, velocity, ExhaustLifetime};
        nextExhaust = (nextExhaust + 1) % ExhaustLimit;
        const double ground = trackSurfaceY(origin.x);
        const double dustStrength = intensity * (1.0 - smoothRange(origin.y - ground, 12.0, 76.0));
        if (dustStrength > 0.10 && nextExhaust % 3 == 0) {
            const double slope = 0.5 * (trackSurfaceY(origin.x + 1.0) - trackSurfaceY(origin.x - 1.0));
            emitDust({{origin.x, ground}, ground, slope}, scatter * 2.0,
                     12.0 + 20.0 * dustStrength, dustStrength, 0.9);
        }
    }
}

// ANM-047
void collectPickup(const TrackObject& object, Point center) {
    pendingPickups[object.section] |= object.bit;
    while (!pendingPickups.empty()) {
        const auto first = pendingPickups.begin();
        if (first->first != clearedSections || first->second != sectionMask(clearedSections)) {
            break;
        }
        pendingPickups.erase(first);
        ++clearedSections;
    }
    int amount = CoinPoints;
    if (object.kind == ObjectKind::Coin) {
        ++coinCount;
        score += CoinPoints;
    } else {
        const double before = energy;
        energy = std::min(EnergyCapacity, energy + CellEnergy);
        amount = int(std::lround(energy - before));
    }
    pickupFlashes[nextFlash] = {center, object.kind, FlashSeconds, amount};
    nextFlash = (nextFlash + 1) % FlashLimit;
}

// ANM-046
void checkTrackContacts(double oldX) {
    constexpr double searchRadius = 124.0;
    const double sine = std::sin(chassis.pitch), cosine = std::cos(chassis.pitch);
    const double tireReach = HalfAxle * std::abs(cosine) + wheelRadius + RockContactRadius;
    int rock = -1;
    visitTrack(roverX - searchRadius, roverX + searchRadius, [&](const TrackObject& object) {
        const double dx = object.x - roverX;
        if (object.kind == ObjectKind::Rock) {
            if (std::abs(dx) <= tireReach && (grounded || roverY - wheelSupport(roverX, roverPitch) < 22.0)) {
                rock = object.section;
                if (rock != touchingRock) {
                    const double impact = std::min(1.0, std::abs(roverSpeed) / NitroSpeed);
                    energy = std::max(0.0, energy - (2.5 + 8.0 * impact) * (1.0 - 0.20 * wheelExpansion()));
                    roverSpeed *= 0.76 + 0.08 * wheelExpansion();
                }
            }
            return;
        }
        if (collected(object)) {
            return;
        }
        const Point center = pickupCenter(object);
        const double dy = center.y - chassis.position.y;
        const double x = dx * cosine + dy * sine;
        const double y = -dx * sine + dy * cosine;
        const double gapX = std::max(0.0, std::abs(x) - 78.0);
        const double gapY = y - std::clamp(y, -8.0, 66.0);
        const double radius = object.kind == ObjectKind::Coin ? 12.0 : 15.0;
        const bool passedCenter = grounded && object.x >= std::min(oldX, roverX) && object.x <= std::max(oldX, roverX);
        if (passedCenter || gapX * gapX + gapY * gapY <= radius * radius) {
            collectPickup(object, center);
        }
    });
    touchingRock = rock;
}

// ANM-045
void startNitro() {
    if (grounded && energy > 0.0 && boostTime <= 0.0 && nitro >= NitroCost && !pedalHeld(brakeInput)) {
        nitro -= NitroCost;
        boostTime = NitroSeconds;
    }
}

// ANM-110
bool bridgeChallengeComplete(const ChallengeDefinition& challenge) {
    if (!grounded || settling || roverX < challenge.finishX) return false;
    for (const auto& wheel : wheels) {
        if (!wheel.contacting || wheel.surface.bridge >= 0 ||
            wheel.center.x - wheel.radius < challenge.finishX + 2.0) return false;
    }
    return true;
}

// ANM-111
void activateChallenges(double oldX) {
    for (int i = 0; i < ChallengeCount; ++i) {
        const auto& challenge = Challenges[i];
        auto& run = challengeRuns[i];
        if (run.state != ChallengeState::Upcoming) continue;
        if (std::max(oldX, roverX) >= challenge.startX && std::min(oldX, roverX) <= challenge.finishX) {
            run.entered = true;
        }
        if (run.entered && (i == 0 || challengeRuns[i - 1].state == ChallengeState::Passed)) {
            run.state = ChallengeState::Active;
        }
    }
}

// ANM-112
void endRun(const char* reason) {
    activateChallenges(roverX);
    for (auto& run : challengeRuns) {
        if (run.state == ChallengeState::Active) {
            run.state = ChallengeState::Failed;
            run.failureReason = reason;
        }
    }
    showScreen(Screen::GameOver);
}

// ANM-113
void updateChallenges(double dt, double oldX) {
    activateChallenges(oldX);
    for (int i = 0; i < ChallengeCount; ++i) {
        const auto& challenge = Challenges[i];
        auto& run = challengeRuns[i];
        run.notice = std::max(0.0, run.notice - dt);
        if (run.state != ChallengeState::Active) continue;
        run.elapsed += dt;
        if (challenge.timeLimit > 0.0 && run.elapsed > challenge.timeLimit) {
            roverSpeed = 0.0;
            endRun("TIME LIMIT EXPIRED");
            return;
        }
        if (challenge.completed(challenge)) {
            run.state = ChallengeState::Passed;
            run.notice = ChallengeNoticeSeconds;
            score += challenge.reward;
        }
    }
}

// ANM-048
void updateArcade(double dt, double drive, double oldX) {
    arcadeTime += dt;
    checkpointNotice = std::max(0.0, checkpointNotice - dt);
    gravityNotice = std::max(0.0, gravityNotice - dt);
    colonyNotice = std::max(0.0, colonyNotice - dt);
    bridgeNotice = std::max(0.0, bridgeNotice - dt);
    const int bridge = bridgeAt(roverX, 105.0);
    if (bridge >= 0 && bridge != occupiedBridge) bridgeNotice = 3.0;
    occupiedBridge = bridge;
    for (FlipNotice& notice : flipNotices) {
        notice.remaining = std::max(0.0, notice.remaining - dt);
    }
    const int colony = colonyAt(roverX);
    if (colony >= 0 && colony != occupiedColony) {
        announcedColony = colony;
        colonyNotice = 3.2;
    }
    occupiedColony = colony;
    const double zone = gravityZoneStrength(roverX);
    if (!inGravityZone && zone > 0.10) {
        gravityNotice = 2.4;
        inGravityZone = true;
    } else if (zone == 0.0) {
        inGravityZone = false;
    }
    for (PickupFlash& flash : pickupFlashes) {
        flash.life = std::max(0.0, flash.life - dt);
    }

    const double load = std::abs(drive) / MarsDrive.forwardThrust;
    const double drain = 0.48 * std::abs(roverSpeed) / MarsDrive.forwardLimit + 2.55 * load
                       + 1.2 * std::max(0.0, load - 1.0);
    energy = std::max(0.0, energy - drain * dt);
    checkTrackContacts(oldX);

    farthestDistance = std::max(farthestDistance, runDistance());
    const int checkpoint = int(farthestDistance / CheckpointMeters);
    if (checkpoint > reachedCheckpoint) {
        score += static_cast<long long>(checkpoint - reachedCheckpoint) * CheckpointPoints;
        reachedCheckpoint = checkpoint;
        checkpointNotice = 2.65;
    }
    updateChallenges(dt, oldX);
    bestDistance = std::max(bestDistance, farthestDistance);
    bestScore = std::max(bestScore, score);
    if (screen != Screen::Playing) return;

    if (energy <= 0.0) {
        boostTime = 0.0;
        const double gravity = -gravityAt(roverX) * std::sin(roverPitch);
        const bool canRoll = std::abs(gravity) > MarsDrive.rollingResistance + 0.5
                          && (roverX > StartingX || gravity > 0.0);
        if (grounded && std::abs(roverSpeed) < 3.5 && !canRoll) {
            strandedTime += dt;
            if (strandedTime >= 1.25) {
                roverSpeed = 0.0;
                endRun("ENERGY DEPLETED");
            }
            return;
        }
    }
    strandedTime = 0.0;
}

// ANM-028
void updateCamera(double dt) {
    const double reversing = std::clamp(-roverSpeed / (MaxBackwardSpeed * wheelSpeedRatio()), 0.0, 1.0);
    const double lead = grounded ? 0.0 : std::clamp(roverSpeed * 0.12, -48.0, 48.0);
    const double targetX = std::max(0.0, roverX - SceneWidth * (1.0 / 3.0 + 0.14 * reversing) + lead);
    double targetY = std::max(0.0, roverY - SceneHeight * (rocketFlight ? 0.58 : 0.51));
    if (!grounded) {
        const double landingX = std::max(StartingX, roverX + roverSpeed * 0.65);
        const double terrainLimit = std::max(0.0, trackSurfaceY(landingX) - 130.0);
        const double roverLimit = std::max(0.0, chassis.position.y - 415.0);
        targetY = std::max(roverLimit, std::min(targetY + std::max(0.0, verticalSpeed) * 0.06, terrainLimit));
    }
    cameraX += (targetX - cameraX) * (1.0 - std::exp(-8.0 * dt));
    cameraY += (targetY - cameraY) * (1.0 - std::exp(-(grounded ? 6.0 : 8.0) * dt));
}

// ANM-001
void tick(int) {
    const int now = glutGet(GLUT_ELAPSED_TIME);
    const double elapsed = std::clamp((double(now) - lastUpdateMs) / 1000.0, 0.0, MaxFrameTime);
    lastUpdateMs = now;
    screenAge += elapsed;
    if (screen == Screen::Menu || screen == Screen::Controls) {
        menuTime += elapsed;
    }
    if (screen == Screen::Playing && elapsed > 0.0) {
        const int substeps = int(std::ceil(elapsed / MaxStep));
        for (int step = 0; step < substeps && screen == Screen::Playing; ++step) {
            updateGame(elapsed / substeps);
        }
    }
    framePending = true;
    glutPostRedisplay();
    glutTimerFunc(TimerIntervalMs, tick, 0);
}

// OBJ-055, OBJ-056, ANM-057
void drawPedal(Rect bounds, const char* label, bool pressed, Color accent) {
    drawPlate(bounds, 10, {35, 28, 44}, pressed ? accent : Color{177, 181, 189});
    const Rect bezel = {bounds.left + 2, bounds.bottom + 2, bounds.right - 2, bounds.top - 2};
    drawPlate(bezel, 8, {24, 24, 39}, {62, 65, 85});
    const Rect face = {bounds.left + 7, bounds.bottom + 8, bounds.right - 7, bounds.top - 8};
    drawPlate(face, 6, pressed ? Color{111, 45, 57} : Color{37, 35, 52},
                      pressed ? Color{171, 88, 64} : Color{88, 94, 117});
    const double middle = (bounds.left + bounds.right) / 2;
    drawPlate({middle - 28, face.top - 7, middle + 28, face.top - 4}, 1.5,
              pressed ? accent : mixColor({120, 116, 140}, accent, 0.53), accent);
    for (double side : {-1.0, 1.0}) {
        const double x = middle + side * 71;
        for (int groove = 0; groove < 3; ++groove) {
            const double y = face.bottom + 11 + 5 * groove;
            drawBeam({x - 6, y}, {x + 6, y + 1}, 1.25, {148, 151, 169});
        }
    }
    const auto* glyph = reinterpret_cast<const unsigned char*>(label);
    const double size = std::min(16.5, 14600.0 / glutStrokeLength(GLUT_STROKE_ROMAN, glyph));
    drawText({middle, (bounds.bottom + bounds.top - size) / 2}, label, size, RoverIvory, true);
}

// OBJ-045, OBJ-046, ANM-053
void drawMeter(double x, const char* label, double value, Color color) {
    constexpr double width = 136.0;
    char number[16];
    std::snprintf(number, sizeof(number), "%.0f%%", value);
    drawPlate({x, 607, x + width, 615}, 4, {71, 57, 77}, {83, 69, 89});
    const double fill = width * value / 100.0;
    if (fill > 0) {
        drawPlate({x, 607, x + fill, 615}, std::min(4.0, fill / 2),
                  mixColor(color, Ink, 0.22), color);
    }
    drawText({x, 629}, label, 9.5, RoverIvory);
    drawText({x + width - 17, 626}, number, 12, color, true);
}

// OBJ-052, ANM-056
void drawCheckpointNotice() {
    if (checkpointNotice > 0.0) {
        char milestone[48], bonus[32];
        std::snprintf(milestone, sizeof(milestone), "CHECKPOINT  %.0f M", reachedCheckpoint * CheckpointMeters);
        std::snprintf(bonus, sizeof(bonus), "+%d SCORE", CheckpointPoints);
        drawTint({450, 531, 750, 580}, {22, 18, 34, 223});
        drawRect({450, 577, 750, 580}, EnergyMint);
        drawText({600, 554}, milestone, 13, RoverIvory, true);
        drawText({600, 538}, bonus, 9, EnergyMint, true);
    }
}

// OBJ-070, ANM-083
void drawFlipNotices() {
    double y = 500.0;
    for (int direction = 0; direction < 2; ++direction) {
        const FlipNotice& notice = flipNotices[direction];
        if (notice.remaining <= 0.0) {
            continue;
        }
        const char* name = direction == 0 ? "FRONTFLIP" : "BACKFLIP";
        const Color accent = direction == 0 ? LightGold : NitroBlue;
        const double appear = smoothRange(FlipNoticeSeconds - notice.remaining, 0.0, 0.16);
        const double opacity = appear * smoothRange(notice.remaining, 0.0, 0.44);
        const double bottom = y - 15.0 * (1.0 - appear);
        const Rect bounds = {476, bottom - 15, 724, bottom + 15};
        char label[48];
        const long long points = static_cast<long long>(notice.count) * FlipPoints;
        if (notice.count == 1) {
            std::snprintf(label, sizeof(label), "%s +%lld", name, points);
        } else {
            std::snprintf(label, sizeof(label), "%s x%d +%lld", name, notice.count, points);
        }
        drawTint(bounds, withOpacity({22, 18, 34, 223}, opacity));
        drawTint({bounds.left, bounds.top - 2.5, bounds.right, bounds.top}, withOpacity(accent, opacity));
        drawText({600, bottom - 5}, label, 13, withOpacity(RoverIvory, opacity), true);
        y -= 36.0;
    }
}

// OBJ-083, ANM-108
void drawBridgeNotice(){
    if (bridgeNotice <= 0.0) return;
    const double opacity = std::min(1.0, bridgeNotice * 2.5);
    drawTint({854, 543, 1102, 580}, withOpacity({24, 24, 41, 229}, opacity));
    drawTint({854, 577, 1102, 580}, withOpacity(LightGold, opacity));
    drawText({978, 555}, "SUSPENSION BRIDGE", 12, withOpacity(RoverIvory, opacity), true);
}

// OBJ-084, ANM-114
bool drawChallengeHud() {
    if (screen == Screen::GameOver) return false;
    int selected = -1, upcomingIndex = -1, passedIndex = -1;
    for (int i = 0; i < ChallengeCount; ++i) {
        const auto& challenge = Challenges[i];
        const auto& run = challengeRuns[i];
        if (run.state == ChallengeState::Active) {
            selected = i;
            break;
        }
        if (run.state == ChallengeState::Passed && run.notice > 0.0) passedIndex = i;
        if (run.state == ChallengeState::Upcoming && (i == 0 || challengeRuns[i - 1].state == ChallengeState::Passed) &&
            roverX >= challenge.startX - ChallengePreviewDistance && roverX < challenge.startX) {
            upcomingIndex = i;
        }
    }
    if (selected < 0) {
        selected = passedIndex >= 0 && (upcomingIndex < 0 ||
            challengeRuns[passedIndex].notice > ChallengeNoticeSeconds - 0.65) ? passedIndex : upcomingIndex;
    }
    if (selected < 0) return false;

    const auto& challenge = Challenges[selected];
    const auto& run = challengeRuns[selected];
    const bool passed = run.state == ChallengeState::Passed;
    const bool upcoming = run.state == ChallengeState::Upcoming;
    const Color accent = passed ? EnergyMint : LightGold;
    constexpr Rect box = {820, 415, 1160, 534};
    glEnable(GL_BLEND);
    drawPlate(box, 7, {24, 22, 38, 239}, {52, 42, 62, 233});
    drawRect({box.left + 1, box.top - 3, box.right - 1, box.top}, accent);
    glDisable(GL_BLEND);

    char header[64], status[48], reward[24];
    if (challenge.timeLimit > 0.0) {
        std::snprintf(header, sizeof(header), "CHALLENGE %02d  /  %.1f S", challenge.id,
                      std::max(0.0, challenge.timeLimit - run.elapsed));
    } else {
        std::snprintf(header, sizeof(header), "CHALLENGE %02d", challenge.id);
    }
    std::snprintf(reward, sizeof(reward), "+%d SCORE", challenge.reward);
    drawText({832, 514}, header, 9.5, accent);
    if (!passed) drawText({1089, 514}, upcoming ? "UPCOMING" : "ACTIVE", 9.5, accent, true);
    drawText({832, 494}, passed ? "CHALLENGE PASSED" : challenge.name, 15.0, passed ? accent : RoverIvory);
    drawText({832, 476}, passed ? challenge.name : challenge.objective, 10.5, RoverIvory);
    drawText({832, 459}, passed ? "Stable ground reached" : challenge.controls, 9.5, {185, 179, 203});

    const double progress = passed ? 1.0 : std::clamp((roverX - challenge.startX) /
                                                    (challenge.finishX - challenge.startX), 0.0, 0.99);
    if (upcoming) {
        std::snprintf(status, sizeof(status), "START IN %.0f M", (challenge.startX - roverX) / WorldUnitsPerMeter);
    } else if (!passed && roverX >= challenge.finishX) {
        std::snprintf(status, sizeof(status), "REACH STABLE GROUND");
    } else {
        std::snprintf(status, sizeof(status), "%.0f%% COMPLETE", progress * 100.0);
    }
    drawText({832, 441}, status, 9.5, accent);
    drawText({1060, 441}, reward, 10.5, accent);
    constexpr Rect track = {832, 427, 1148, 434};
    drawRect(track, {69, 59, 81});
    if (progress > 0.0) {
        drawRect({track.left, track.bottom, track.left + (track.right - track.left) * progress, track.top}, accent);
    }
    return true;
}

// OBJ-050, OBJ-051, ANM-054
void drawGravityHud() {
    const double fraction = gravityAt(roverX) / MarsDrive.gravity;
    const Color accent = mixColor({198, 169, 173}, GravityCyan, gravityZoneStrength(roverX));
    char label[28];
    std::snprintf(label, sizeof(label), "GRAVITY  %.0f%%", fraction * 100);
    drawTint({40, 553, 205, 580}, {27, 22, 45, 212});
    drawRect({40, 553, 42, 580}, accent);
    drawText({51, 562}, label, 9, accent);
    drawRect({153, 563, 195, 567}, {76, 70, 107});
    drawRect({153, 563, 153 + 42 * fraction, 567}, accent);
    if (gravityNotice > 0.0) {
        const double opacity = std::min(1.0, gravityNotice * 2.0);
        drawTint({40, 508, 251, 542}, {32, 27, 62, GLubyte(229 * opacity)});
        drawTint({40, 539, 251, 542}, {146, 207, 250, GLubyte(237 * opacity)});
        drawText({145.5, 521}, "LOW GRAVITY ZONE", 11,
                 {181, 236, 255, GLubyte(255 * opacity)}, true);
    }
}

// OBJ-053, ANM-055
void drawColonyNotice() {
    if (colonyNotice <= 0.0) {
        return;
    }
    const double opacity = smoothRange(colonyNotice, 0, 0.64) * (1 - smoothRange(colonyNotice, 2.99, 3.2));
    const Color accent = mixColor({252, 185, 134}, {157, 207, 249}, sceneLight.night);
    glEnable(GL_BLEND);
    drawPlate({40, 457, 305, 500}, 5, withOpacity({22, 24, 46, 225}, opacity),
              withOpacity({59, 52, 73, 215}, opacity));
    drawRect({40, 467, 42.5, 490}, withOpacity(accent, opacity));
    glDisable(GL_BLEND);
    drawText({54, 483}, "MARTIAN SETTLEMENT", 7.2, withOpacity(accent, opacity));
    const int nameCount = sizeof(Mars::ColonyNames) / sizeof(*Mars::ColonyNames);
    drawText({54, 466}, Mars::ColonyNames[announcedColony % nameCount], 12, withOpacity(RoverIvory, opacity));
}

void drawAbilityButton(const Button& button);
void drawFlipButton(const Button& button);

// OBJ-044, OBJ-045, OBJ-046, OBJ-047, OBJ-048, OBJ-049, OBJ-050, OBJ-054, OBJ-055, OBJ-056, ANM-052
void drawHud() {
    constexpr Color secondary = {239, 193, 170};
    constexpr Color panelBottom = {25, 20, 37, 239};
    constexpr Color panelTop = {56, 43, 65, 215};
    char speed[32], distance[40], peak[32], scoreText[32], coinText[32];
    std::snprintf(speed, sizeof(speed), "%.0f", std::abs(roverSpeed) * 3.6 / WorldUnitsPerMeter);
    std::snprintf(distance, sizeof(distance), "%.1f", runDistance());
    std::snprintf(peak, sizeof(peak), "PEAK %.1f", farthestDistance);
    std::snprintf(scoreText, sizeof(scoreText), "SCORE  %lld", score);
    std::snprintf(coinText, sizeof(coinText), "COINS  %lld", coinCount);

    glEnable(GL_BLEND);
    drawPlate({40, 595, 286, 652}, 7, panelBottom, panelTop);
    drawPlate({305, 595, 800, 652}, 7, panelBottom, panelTop);
    drawPlate({820, 594, 1160, 652}, 7, panelBottom, panelTop);
    glDisable(GL_BLEND);
    drawPlate({40, 606, 43, 641}, 1.5, RoverOrange, LightGold);
    drawRect({954, 607, 955, 641}, {132, 97, 113});
    drawRect({635, 606, 636, 640}, {132, 97, 113});
    drawText({55, 609}, "MARS", 29, RoverIvory);
    drawText({161, 614}, "ROVER CLIMB", 12.6, secondary);
    drawText({838, 633}, "SPEED / KM/H", 9.5, secondary);
    drawText({974, 633}, "DISTANCE / M", 9.5, secondary);
    drawText({1083, 634}, peak, 7.8, secondary);
    drawText({837, 603}, speed, 25, RoverIvory);
    const char* driveStatus = roverSpeed < -0.5 ? "REV" : !grounded ? "AIR" : "FWD";
    drawText({909, 605}, driveStatus, 9.0, roverSpeed < -0.5 || !grounded ? GravityCyan : secondary);
    drawText({973, 603}, distance, 25, RoverIvory);
    drawMeter(324, "ENERGY", energy, energy <= 25.0 ? Color{255, 138, 97} : EnergyMint);
    drawMeter(481, "NITRO", nitro, boostTime > 0.0 ? Color{160, 233, 255} : NitroBlue);
    drawText({654, 625}, scoreText, 12, RoverIvory);
    drawText({654, 606}, coinText, 11, CoinGold);

    drawPedal(BrakePedal, rocketFlight ? "FLY BACKWARD" : "BRAKE / REVERSE", pedalHeld(brakeInput), {247, 136, 124});
    drawPedal(AcceleratorPedal, rocketFlight ? "FLY FORWARD" : "ACCELERATOR", pedalHeld(acceleratorInput), LightGold);
    for (const Button& button : Buttons) {
        if (button.action == Action::Rocket || button.action == Action::Wheels) {
            drawAbilityButton(button);
        } else if (button.action == Action::Frontflip || button.action == Action::Backflip) {
            drawFlipButton(button);
        }
    }
    const char* hint = rocketFlight ?
        "A / LEFT  FLY BACKWARD   |   D / RIGHT  FLY FORWARD   |   G / H  FLIPS   |   P  PAUSE   |   R  RESET" :
        "A / LEFT  BRAKE / REVERSE   |   D / RIGHT  DRIVE   |   G / H  FLIPS   |   SPACE  NITRO   |   P  PAUSE   |   R  RESET";
    drawText({SceneWidth / 2.0, 13}, hint,
             8.3, secondary, true);

    drawGravityHud();
    drawCheckpointNotice();
    drawColonyNotice();
    if (!drawChallengeHud()) drawBridgeNotice();
    drawFlipNotices();
}

// OBJ-043, ANM-051
void drawPickupFlashes() {
    for (const PickupFlash& flash : pickupFlashes) {
        if (flash.life > 0.0){
            const double remaining = flash.life / FlashSeconds;
            const Point tip = {flash.origin.x, flash.origin.y + 10.0 + 32.0 * (1.0 - remaining)};
            const bool coin = flash.kind == ObjectKind::Coin;
            Color color = coin ? CoinGold : EnergyMint;
            color.alpha = GLubyte(255 * remaining);
            char label[24];
            if (coin) {
                std::snprintf(label, sizeof(label), "+%d", flash.amount);
            } else if (flash.amount > 0) {
                std::snprintf(label, sizeof(label), "+%d ENERGY", flash.amount);
            } else {
                std::snprintf(label, sizeof(label), "ENERGY FULL");
            }
            drawText(tip, label, coin ? 12 : 10, color, true);
        }
    }
}

// OBJ-075, OBJ-076, ANM-093
void drawAbilityButton(const Button& button) {
    const bool rocket = button.action == Action::Rocket;
    const bool hover = screen == Screen::Playing && contains(button.bounds, pointer);
    const bool pressed = hover && pressedButton == &button;
    const Rect box = button.bounds;
    char status[40];
    double fill = 0.0;
    Color accent = rocket ? NitroBlue : LightGold;
    if (rocket) {
        if (rocketFlight) {
            const char* phase = grounded ? "LIFTING OFF" : verticalSpeed > 15.0 ?
                                "ASCENDING" : verticalSpeed < -15.0 ? "LANDING" : "ASSISTED FLIGHT";
            std::snprintf(status, sizeof(status), "%s", phase);
            fill = rocketTime / RocketSeconds;
        } else if (rocketCooldown > 0.0) {
            std::snprintf(status, sizeof(status), "COOLDOWN  %.1fs", rocketCooldown);
            fill = 1.0 - rocketCooldown / RocketCooldownSeconds;
            accent = {140, 153, 185};
        } else if (!grounded || energy <= 0.0) {
            std::snprintf(status, sizeof(status), "%s", !grounded ? "LAND TO RECHARGE" : "NO ENERGY");
            fill = 1.0;
            accent = {140, 153, 185};
        } else {
            std::snprintf(status, sizeof(status), "READY");
            fill = 1.0;
        }
    } else {
        fill = wheelExpansion();
        const char* state = wheelsExpanded ? (fill >= 1.0 ? "EXPANDED" : "EXPANDING")
                                           : (fill <= 0.0 ? "NORMAL" : "CONTRACTING");
        std::snprintf(status, sizeof(status), "%s%s", state, wheelRadiusBlocked ? " / WAIT" : "");
        if (fill > 0.0) {
            accent = EnergyMint;
        }
    }

    drawPlate(box, 8, {26, 24, 42}, hover ? accent : mixColor(accent, Ink, 0.30));
    drawPlate({box.left + 2, box.bottom + 2, box.right - 2, box.top - 2}, 6, {28, 28, 44},
              pressed ? Color{111, 68, 74} : Color{65, 66, 91});
    const Point icon = {box.left + 26, box.bottom + 40};
    glPushMatrix();
    glTranslated(icon.x, icon.y, 0);
    if (rocket) {
        drawFacet({105, 124, 153}, RoverIvory, {{-5, 1}, {-4, 8}, {0, 15}, {4, 8}, {5, 1}, {4, -7}, {-4, -7}});
        drawPolygon(accent, {{-4, -1}, {-10, -8}, {-4, -7}, {4, -7}, {10, -8}, {4, -1}});
        drawDisk({0, 5}, 2.7, {84, 179, 235}, {35, 63, 101});
        drawFacet({62, 123, 246}, {207, 239, 255}, {{-3, -8}, {3, -8}, {0, -15}});
    } else {
        const double radius = 11.0 + 3.0 * fill;
        drawDisk({0, 0}, radius, {81, 89, 110}, {32, 34, 49});
        drawDisk({0, 0}, radius * 0.73, accent, {86, 107, 128});
        drawDisk({0, 0}, radius * 0.48, {44, 48, 68}, {124, 142, 158});
        drawDisk({0, 0}, 2.5, RoverIvory, accent);
    }
    glPopMatrix();
    drawText({box.left + 47, box.bottom + 46}, button.label, 11.2, RoverIvory);
    drawText({box.left + 47, box.bottom + 27}, status, 10.0, accent);
    const Rect track = {box.left + 11, box.bottom + 10, box.right - 11, box.bottom + 15};
    drawRect(track, {40, 37, 55});
    drawRect({track.left, track.bottom, track.left + (track.right - track.left) * fill, track.top}, accent);
}

// OBJ-077, OBJ-078, ANM-101
void drawFlipButton(const Button& button) {
    const int direction = button.action == Action::Frontflip ? 0 : 1;
    const bool active = airFlips.direction == direction;
    const bool ready = canStartFlip(direction);
    const bool hover = ready && contains(button.bounds, pointer);
    const bool pressed = hover && pressedButton == &button;
    const Rect box = button.bounds;
    const Color color = direction == 0 ? LightGold : NitroBlue;
    const Color accent = active || ready ? color : Color{112, 117, 143};
    drawPlate(box, 8, {26, 24, 42}, hover || active ? accent : mixColor(accent, Ink, 0.30));
    drawPlate({box.left + 2, box.bottom + 2, box.right - 2, box.top - 2}, 6,
              pressed ? Color{63, 45, 69} : Color{28, 28, 44}, {65, 66, 91});

    const Point center = {box.left + 18, box.bottom + 35};
    constexpr double radius = 9.5;
    const double sign = direction == 0 ? -1.0 : 1.0;
    const double initial = FullTurn * 0.18;
    const double sweep = FullTurn * 0.78;
    glPushMatrix();
    glTranslated(center.x, center.y, 0);
    for (int i = 0; i < 22; ++i) {
        const double a = initial + sign * sweep * i / 22.0;
        const double b = initial + sign * sweep * (i + 1) / 22.0;
        drawBeam({radius * std::cos(a), radius * std::sin(a)},
                 {radius * std::cos(b), radius * std::sin(b)}, 1.6, accent);
    }
    const double end = initial + sign * sweep;
    const Point tip = {radius * std::cos(end), radius * std::sin(end)};
    const Point tangent = {-sign * std::sin(end), sign * std::cos(end)};
    const Point base = {tip.x - 5.5 * tangent.x, tip.y - 5.5 * tangent.y};
    drawPolygon(accent, {tip, {base.x - 3.0 * tangent.y, base.y + 3.0 * tangent.x},
                             {base.x + 3.0 * tangent.y, base.y - 3.0 * tangent.x}});
    glPopMatrix();

    const char* status = active ? "ACTIVE" : ready ? "READY" : grounded ? "NEED AIR" :
                         airFlips.direction >= 0 ? "WAIT" : "UNAVAILABLE";
    drawText({box.left + 34, box.bottom + 39}, button.label, 9.3, RoverIvory);
    drawText({box.left + 34, box.bottom + 22}, status, 8.7, accent);
    const Rect track = {box.left + 9, box.bottom + 8, box.right - 9, box.bottom + 12};
    const double fill = active ? airFlips.elapsed / FlipSeconds : ready ? 1.0 : 0.0;
    drawRect(track, {40, 37, 55});
    if (fill > 0.0) drawRect({track.left, track.bottom, track.left + (track.right - track.left) * fill, track.top}, accent);
}

// OBJ-057, OBJ-059, OBJ-060, OBJ-061, OBJ-063, OBJ-065, OBJ-066, OBJ-068, ANM-058
void drawButton(const Button& button) {
    const bool hover = contains(button.bounds, pointer);
    const bool pressed = hover && pressedButton == &button;
    const Rect box = button.bounds;
    const Color accent = button.primary || hover ? LightGold : Color{143, 111, 129};
    const Color top = pressed ? Color{97, 49, 55} : hover ? Color{170, 83, 57}
                            : button.primary ? Color{134, 64, 49} : Color{66, 46, 65};
    drawPlate(box, 7, {36, 25, 43}, accent);
    drawPlate({box.left + 2, box.bottom + 2, box.right - 2, box.top - 2}, 5, {35, 26, 43}, top);
    const Point center = {(box.left + box.right) / 2, (box.bottom + box.top) / 2};
    if (button.label) {
        drawText({center.x, center.y - 7.0 - (pressed ? 1.0 : 0.0)}, button.label, 16, RoverIvory, true);
    } else if (screen == Screen::Paused) {
        drawPolygon(RoverIvory, {{center.x - 5, center.y - 8}, {center.x - 5, center.y + 8},
                                 {center.x + 8, center.y}});
    } else {
        for (double x : {center.x - 6, center.x + 2}) {
            drawRect({x, center.y - 8, x + 4, center.y + 8}, RoverIvory);
        }
    }
}

// OBJ-062, OBJ-064, OBJ-067
void drawPanel(Rect bounds, Color accent) {
    drawMetal(bounds, {31, 21, 36}, {51, 34, 54});
    drawRect({bounds.left, bounds.top - 3, bounds.right, bounds.top}, accent);
}

// OBJ-058
void drawWordmark() {
    const auto stroke = [](std::initializer_list<Point> points) {
        constexpr double width = 6.8;
        for (const Point* p = points.begin(); p + 1 != points.end(); ++p) {
            drawBeam(*p, p[1], width, RoverIvory);
        }
        for (Point p : points) {
            drawDisk(p, width / 2, RoverIvory, RoverIvory);
        }
    };
    glPushMatrix();
    glTranslated(76, 474, 0);
    stroke({{0, 0}, {0, 94}, {37, 34}, {74, 94}, {74, 0}});
    stroke({{93, 0}, {129, 94}, {165, 0}});
    stroke({{105, 31}, {153, 31}});
    stroke({{185, 0}, {185, 94}, {224, 94}, {238, 91}, {247, 84}, {250, 74},
            {247, 64}, {238, 57}, {224, 54}, {185, 54}});
    stroke({{216, 54}, {251, 0}});
    stroke({{333, 83}, {324, 90}, {312, 94}, {294, 94}, {281, 89}, {272, 81},
            {270, 73}, {274, 64}, {286, 57}, {316, 44}, {327, 37}, {334, 28},
            {334, 17}, {327, 8}, {313, 2}, {297, 0}, {280, 3}, {266, 13}});
    glPopMatrix();
}

// OBJ-058
void drawMainMenu() {
    constexpr double shadeX[] = {0, 391, 665, 930};
    constexpr GLubyte opacity[] = {248, 219, 52, 0};
    glEnable(GL_BLEND);
    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i < 4; ++i) {
        setColor({19, 12, 27, opacity[i]});
        glVertex2d(shadeX[i], 0);
        glVertex2d(shadeX[i], SceneHeight);
    }
    glEnd();
    glDisable(GL_BLEND);

    drawRect({76, 388, 350, 391}, RoverOrange);
    drawWordmark();
    drawText({76, 407}, "ROVER CLIMB", 29, LightGold);
    char record[72];
    std::snprintf(record, sizeof(record), "%.1f M   /   %lld PTS", bestDistance, bestScore);
    drawText({76, 90}, "SESSION BEST", 10, LightGold);
    drawText({76, 63}, record, 15, RoverIvory);
}

// OBJ-062
void drawControls() {
    constexpr const char* keys[] = {"A / LEFT", "D / RIGHT", "G", "H", "SPACE", "J", "W", "P / ESC", "R"};
    constexpr const char* actions[] = {"Brake / move backward", "Accelerate / move forward", "Frontflip",
                                      "Backflip", "Nitro boost", "Jump booster", "Expand or contract wheels",
                                      "Pause or resume", "Restart the run"};
    drawTint({0, 0, SceneWidth, SceneHeight}, {16, 11, 26, 116});
    drawPanel({282, 102, 918, 577}, RoverOrange);
    drawText({600, 504}, "CONTROLS", 39, RoverIvory, true);
    for (int i = 0; i < 9; ++i) {
        const double y = 457 - i * 29.0;
        drawRect({329, y - 6, 491, y + 20}, {67, 49, 68});
        drawText({410, y}, keys[i], 13, LightGold, true);
        drawText({527, y}, actions[i], 15, RoverIvory);
    }
    drawText({600, 201}, "G / H perform one flip when airborne and ready. Land upright for +100.", 10.5, RoverIvory, true);
    drawText({600, 185}, "You can also click the pedals, ability buttons and pause icon.", 9.5, RoverIvory, true);
}

// OBJ-064
void drawPauseScreen() {
    drawTint({0, 0, SceneWidth, SceneHeight}, {16, 11, 25, 154});
    drawPanel({404, 205, 796, 473}, NitroBlue);
    drawText({600, 396}, "PAUSED", 44, RoverIvory, true);
}

// OBJ-067
void drawGameOver() {
    constexpr const char* labels[] = {"DISTANCE", "SCORE", "COINS COLLECTED", "BEST DISTANCE"};
    char values[4][32], record[48];
    std::snprintf(values[0], sizeof(values[0]), "%.1f M", runDistance());
    std::snprintf(values[1], sizeof(values[1]), "%lld", score);
    std::snprintf(values[2], sizeof(values[2]), "%lld", coinCount);
    std::snprintf(values[3], sizeof(values[3]), "%.1f M", bestDistance);
    std::snprintf(record, sizeof(record), "SESSION BEST SCORE  %lld", bestScore);

    drawTint({0, 0, SceneWidth, SceneHeight}, {16, 11, 25, 150});
    drawPanel({326, 161, 874, 550}, RoverOrange);
    drawText({600, 480}, "GAME OVER", 43, RoverIvory, true);
    bool challengeFailed = false;
    for (int i = 0; i < ChallengeCount; ++i) {
        const auto& run = challengeRuns[i];
        if (run.state == ChallengeState::Failed) {
            char failure[64];
            std::snprintf(failure, sizeof(failure), "CHALLENGE FAILED - %s", Challenges[i].name);
            drawText({600, 451}, failure, 13, {255, 138, 124}, true);
            drawText({600, 433}, run.failureReason, 10.5, LightGold, true);
            challengeFailed = true;
            break;
        }
    }
    if (!challengeFailed) drawText({600, 449}, crashed ? "ROVER CRASHED" : "ROVER STRANDED", 12, LightGold, true);
    for (int i = 0; i < 4; ++i) {
        const double x = 365 + (i % 2) * 246;
        const double y = 352 - (i / 2) * 88;
        drawRect({x, y, x + 224, y + 74}, {29, 22, 37});
        drawText({x + 15, y + 51}, labels[i], 10, LightGold);
        drawText({x + 15, y + 15}, values[i], 24, RoverIvory);
    }
    drawText({600, 172}, record, 9, LightGold, true);
}
