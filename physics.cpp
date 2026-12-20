// ANM-008
double gravityZoneStrength(double worldX) {
    const double distance = worldX - FirstGravityZone;
    if (distance < 0.0) {
        return 0.0;
    }
    const double x = std::fmod(distance, GravityZoneSpacing);
    const double t = std::clamp(std::min(x, GravityZoneLength - x) / GravityTransition, 0.0, 1.0);
    return t * t * (3.0 - 2.0 * t);
}

// ANM-009
double gravityAt(double worldX) {
    return MarsDrive.gravity * (1.0 - (1.0 - LowGravityFactor) * gravityZoneStrength(worldX));
}

// ANM-105
void considerWheelSegment(WheelSurface& surface, Point a, Point b, double axleX, double radius,
                          bool boulder, int bridge) {
    const double left = std::max(a.x, axleX - radius);
    const double right = std::min(b.x, axleX + radius);
    if (left > right) return;
    const double grade = (b.y - a.y) / (b.x - a.x);
    const double x = std::clamp(axleX + radius * grade / std::hypot(1.0, grade), left, right);
    const double y = a.y + (x - a.x) * grade;
    const double rise = std::sqrt(std::max(0.0, radius * radius - (x - axleX) * (x - axleX)));
    if (y + rise > surface.hubY) {
        surface = {{x, y}, y + rise, (x - axleX) / std::max(0.01, rise), boulder, bridge};
    }
}

// ANM-010
WheelSurface wheelSurface(double axleX, double radius = wheelRadius, const BridgeMotion* forecast = nullptr) {
    double offset = 0.0, slope = 0.0;
    for (int i = 0; i < 4; ++i) {
        const double contactX = axleX + offset;
        slope = (drivingSurfaceY(contactX + 1.0, forecast) -
                 drivingSurfaceY(contactX - 1.0, forecast)) * 0.5;
        offset = radius * slope / std::hypot(1.0, slope);
    }
    const Point contact = {axleX + offset, drivingSurfaceY(axleX + offset, forecast)};
    WheelSurface surface = {contact, contact.y + std::sqrt(radius * radius - offset * offset), slope,
                            false, bridgeAt(contact.x)};
    const int index = nearbyBoulder(axleX, radius);
    if (index != -1) {
        const Boulder boulder = boulderAt(index);
        for (int i = 1; i < 7; ++i) {
            considerWheelSegment(surface, boulder.rim[i - 1], boulder.rim[i], axleX, radius, true, -1);
        }
    }
    const int bridgeIndex = bridgeAt(axleX, radius);
    if (bridgeIndex >= 0) {
        const BridgeLayout& bridge = bridgeLayout(bridgeIndex);
        const int first = std::max(0, int(std::floor((axleX - radius - bridge.start) / BridgeStep)));
        const int last = std::min(BridgeSegments - 1, int(std::floor((axleX + radius - bridge.start) / BridgeStep)));
        for (int i = first; i <= last; ++i) {
            considerWheelSegment(surface, bridgeDeckPoint(bridge, i, forecast),
                                 bridgeDeckPoint(bridge, i + 1, forecast), axleX, radius, false, bridgeIndex);
        }
    }
    if (axleX + radius >= CanyonLeft && axleX - radius <= CanyonRight) {
        constexpr Point rim[] = {
            {CanyonLeft - CanyonPlatform, CanyonBankY}, {CanyonLeft, CanyonBankY},
            {CanyonLeft + CanyonWallWidth, CanyonFloorY}, {CanyonRight - CanyonWallWidth, CanyonFloorY},
            {CanyonRight, CanyonBankY}, {CanyonRight + CanyonPlatform, CanyonBankY}
        };
        for (int i = 1; i < 6; ++i) {
            considerWheelSegment(surface, rim[i - 1], rim[i], axleX, radius, false, -1);
        }
    }
    return surface;
}

// ANM-011
double axleHeight(double x, double& pitch, double radius = wheelRadius) {
    double y = 0.0;
    if (nearbyBoulder(x, HalfAxle + radius) != -1 || bridgeAt(x, HalfAxle + radius) >= 0) {
        double low = -1.45, high = 1.45;
        for (int i = 0; i < 16; ++i) {
            pitch = (low + high) * 0.5;
            const double halfWidth = HalfAxle * std::cos(pitch);
            const double rearY = wheelSurface(x - halfWidth, radius).hubY;
            const double frontY = wheelSurface(x + halfWidth, radius).hubY;
            if (frontY - rearY > AxleSeparation * std::sin(pitch)) {
                low = pitch;
            } else {
                high = pitch;
            }
        }
        pitch = (low + high) * 0.5;
        const double halfWidth = HalfAxle * std::cos(pitch);
        return 0.5 * (wheelSurface(x - halfWidth, radius).hubY + wheelSurface(x + halfWidth, radius).hubY);
    }
    for (int i = 0; i < 4; ++i) {
        const double halfWidth = HalfAxle * std::cos(pitch);
        const double rearY = wheelSurface(x - halfWidth, radius).hubY;
        const double frontY = wheelSurface(x + halfWidth, radius).hubY;
        const double angle = std::atan2(frontY - rearY, 2.0 * halfWidth);
        pitch = angle;
        y = (rearY + frontY) / 2.0;
    }
    return y;
}

// ANM-012
double wheelSupport(double x, double pitch, const BridgeMotion* forecast = nullptr) {
    const double halfWidth = HalfAxle * std::cos(pitch);
    const double rise = HalfAxle * std::sin(pitch);
    return std::max(wheelSurface(x - halfWidth, wheelRadius, forecast).hubY + rise,
                    wheelSurface(x + halfWidth, wheelRadius, forecast).hubY - rise);
}

// ANM-013
double chassisFloor(double x, double pitch, const BridgeMotion* forecast = nullptr) {
    constexpr Point outline[] = {
        {-104, 20}, {-85, 11}, {-37, 7}, {-35, -6}, {-19, -6}, {-19, 7},
        {19, 7}, {19, -6}, {35, -6}, {44, 13}, {91, 11}, {105, 20},
        {104, 33}, {87, 46}, {72, 50}, {54, 89}, {37, 122}, {20, 132}, {3, 136},
        {-29, 129}, {-49, 50}, {-83, 108}, {-86, 104}, {-80, 52}, {-100, 39}, {-104, 20}
    };
    const double cosine = std::cos(pitch), sine = std::sin(pitch);
    const int rockIndex = nearbyBoulder(x, 145.0);
    const Boulder rock = rockIndex != -1 ? boulderAt(rockIndex) : Boulder{};
    double floor = 0.0;
    for (unsigned side = 1; side < sizeof(outline) / sizeof(outline[0]); ++side) {
        const Point a = outline[side - 1], b = outline[side];
        const int samples = std::max(1, int(std::ceil(std::hypot(b.x - a.x, b.y - a.y) / 9.0)));
        for (int i = 0; i < samples; ++i) {
            const double t = double(i) / samples;
            const double localX = a.x + (b.x - a.x) * t;
            const double localY = a.y + (b.y - a.y) * t;
            const double worldX = x + cosine * localX - sine * localY;
            double ground = drivingSurfaceY(worldX, forecast);
            if (rockIndex != -1) {
                ground = boulderSurfaceY(rock, worldX, ground);
            }
            floor = std::max(floor, ground - sine * localX - cosine * localY);
        }
    }
    return floor + 0.6;
}

// ANM-079
ChassisPose airborneChassis(double x, double y, double pitch) {
    const double cosine = std::cos(pitch), sine = std::sin(pitch);
    return {{x + airBodyOffset.x * cosine - airBodyOffset.y * sine,
             y + airBodyOffset.x * sine + airBodyOffset.y * cosine},
            std::remainder(pitch + airBodyPitchOffset, FullTurn)};
}

// ANM-080
double airborneBodyFloor(double x, double pitch, const BridgeMotion* forecast = nullptr) {
    const ChassisPose pose = airborneChassis(x, 0.0, pitch);
    return chassisFloor(pose.position.x, pose.pitch, forecast) - pose.position.y;
}

// ANM-109
void advanceBridge(BridgeMotion& motion, const double (&load)[BridgeSegments + 1], double dt) {
    double forces[BridgeSegments + 1] = {};
    for (int i = 1; i < BridgeSegments; ++i) {
        const Spring& node = motion.deck[i];
        const double neighbors = motion.deck[i - 1].displacement + motion.deck[i + 1].displacement;
        forces[i] = BridgeCoupling * (neighbors - 2.0 * node.displacement) - load[i];
    }
    for (int i = 1; i < BridgeSegments; ++i) {
        Spring& node = motion.deck[i];
        node.velocity += (forces[i] - BridgeRestore * node.displacement - BridgeDamping * node.velocity) * dt;
        node.displacement += node.velocity * dt;
        if (node.displacement < -BridgeMaxSag || node.displacement > BridgeMaxRise) {
            node.displacement = std::clamp(node.displacement, -BridgeMaxSag, BridgeMaxRise);
            node.velocity = 0.0;
        }
    }
}

// ANM-106
void updateBridge(double dt) {
    const int index = bridgeAt(roverX, HalfAxle + wheelRadius + 55.0);
    if (index >= 0 && bridgeMotion.index != index) {
        bridgeMotion = {};
        bridgeMotion.index = index;
    }
    if (bridgeMotion.index < 0) return;
    const BridgeLayout& bridge = bridgeLayout(bridgeMotion.index);
    double load[BridgeSegments + 1] = {};
    const double rearFraction = std::clamp(0.5 + 0.014 * (wheels[0].spring.displacement - wheels[1].spring.displacement),
                                           0.30, 0.70);
    if (grounded) {
        for (int i = 0; i < 2; ++i) {
            const auto& wheel = wheels[i];
            if (!wheel.contacting || wheel.surface.bridge != bridge.index) continue;
            const double share = !wheels[1 - i].contacting ? 1.0 : i == 0 ? rearFraction : 1.0 - rearFraction;
            const double weight = gravityAt(roverX) * BridgeMassRatio * share;
            const double position = std::clamp((wheel.surface.contact.x - bridge.start) / BridgeStep, 0.0, double(BridgeSegments));
            const int node = std::min(BridgeSegments - 1, int(position));
            load[node] += weight * (1.0 - position + node);
            load[node + 1] += weight * (position - node);
        }
    }
    advanceBridge(bridgeMotion, load, dt);
}

// ANM-107
void applyBridgeImpact(const WheelSurface& surface, double impact) {
    if (surface.bridge < 0 || surface.bridge != bridgeMotion.index) return;
    const double position = std::clamp((surface.contact.x - bridgeLayout(surface.bridge).start) / BridgeStep,
                                       0.0, double(BridgeSegments));
    const int node = std::min(BridgeSegments - 1, int(position));
    const double impulse = std::min(280.0, impact) * BridgeImpactRatio;
    if (node > 0) bridgeMotion.deck[node].velocity -= impulse * (1.0 - position + node);
    if (node + 1 < BridgeSegments) bridgeMotion.deck[node + 1].velocity -= impulse * (position - node);
}

// ANM-015
void stepSpring(Spring& spring, double force, double dt, double stiffness, double damping, double low, double high) {
    spring.velocity += (force - stiffness * spring.displacement - damping * spring.velocity) * dt;
    spring.displacement += spring.velocity * dt;
    if (spring.displacement <= low || spring.displacement >= high) {
        spring.displacement = std::clamp(spring.displacement, low, high);
        if ((spring.displacement == low && spring.velocity < 0) ||
            (spring.displacement == high && spring.velocity > 0)) {
            spring.velocity = 0;
        }
    }
}

// ANM-017
void updateChassis() {
    const double rearY = wheels[0].center.y + RideHeight - wheels[0].spring.displacement;
    const double frontY = wheels[1].center.y + RideHeight - wheels[1].spring.displacement;
    const double pitch = std::atan2(frontY - rearY, wheels[1].center.x - wheels[0].center.x);
    const double y = (rearY + frontY) * 0.5;
    const double safeY = std::max(y, chassisFloor(roverX, pitch));
    const double lift = safeY - y;
    if (lift > 0.0) {
        for (auto& wheel : wheels) {
            wheel.spring.displacement = std::max(-SpringDroop, wheel.spring.displacement - lift);
            wheel.spring.velocity = std::min(0.0, wheel.spring.velocity);
        }
    }
    chassis = {{roverX, safeY}, pitch};
}

// ANM-014
double groundTraction() {
    const bool oneWheel = settling && (!wheels[0].contacting || !wheels[1].contacting);
    const double expansion = (wheelRadius - WheelRadius) / (ExpandedWheelRadius - WheelRadius);
    return MarsDrive.traction * (1.0 + (ExpandedGripRatio - 1.0) * expansion) * (oneWheel ? 0.79 : 1.0);
}

// ANM-016
void updateSuspension(double acceleration, double dt) {
    const double halfWidth = HalfAxle * std::cos(roverPitch);
    const double rise = HalfAxle * std::sin(roverPitch);
    const double gravity = gravityAt(roverX);
    const double loadTransfer = std::clamp(acceleration * 0.018, -5.2, 5.2);
    for (int i = 0; i < 2; ++i) {
        auto& wheel = wheels[i];
        const double side = i == 0 ? -1.0 : 1.0;
        const double x = roverX + side * halfWidth;
        const WheelSurface surface = wheelSurface(x);
        const double freeY = roverY + side * rise;
        const double gap = freeY - surface.hubY;
        const bool contact = grounded && gap < ContactTolerance;
        const double roadSpeed = surface.bridge >= 0 || wheel.surface.bridge >= 0 ?
            (surface.hubY - wheel.surface.hubY) / dt : surface.slope * (x - wheel.center.x) / dt;
        double roadForce = 0.0;
        if (contact && wheel.contacting) {
            roadForce = std::clamp((roadSpeed - wheel.roadSpeed) / dt, -430.0, 430.0);
        } else if (contact) {
            const double previousGap = std::max(0.0, wheel.center.y - wheel.surface.hubY);
            const double closingSpeed = (previousGap - std::max(0.0, gap)) / (dt * std::hypot(1.0, surface.slope));
            const double impact = wheel.impact > 0 ? wheel.impact : std::clamp(closingSpeed, 0.0, 190.0);
            applyBridgeImpact(surface, impact);
            wheel.spring.velocity += std::min(280.0, impact) * 0.85;
            if (impact > 35.0) {
                const double strength = smoothRange(impact, 32, 260);
                const double trail = std::clamp(-roverSpeed * 0.13, -46.0, 46.0);
                const int count = 2 + int(strength * 3);
                for (int puff = 0; puff < count; ++puff) {
                    const double scatter = trail + (puff - (count - 1) / 2.0) * (16 + 23 * strength);
                    emitDust(surface, scatter, 18 + 5 * puff + 31 * strength, 0.46 + strength * 0.54);
                }
            }
        }
        const double target = contact ? (gravity - MarsDrive.gravity) * 0.006 - side * loadTransfer : -4.8;
        stepSpring(wheel.spring, SpringStiffness * target + roadForce * 0.55, dt,
                   SpringStiffness, SpringDamping, -SpringDroop, SpringBump);
        const double centerY = contact ? surface.hubY : grounded ? std::max(freeY, surface.hubY) : freeY;
        wheel.center = {x, centerY};
        wheel.surface = surface;
        wheel.roadSpeed = roadSpeed;
        wheel.contacting = contact;
        wheel.radius = wheelRadius;
        if (contact || !grounded || !settling || gap > SpringBump * 0.5) {
            wheel.impact = 0.0;
        }
    }
    if (grounded) {
        updateChassis();
    } else {
        chassis = airborneChassis(roverX, roverY, roverPitch);
    }

    const double compression = (wheels[0].spring.displacement + wheels[1].spring.displacement) * 0.5;
    const double lean = std::clamp(-acceleration * 0.015, -3.4, 3.4);
    const double bob = std::clamp(-compression * 0.28, -3.2, 1.6);
    stepSpring(driverLean, 114.0 * lean, dt, 114.0, 16.0, -3.7, 3.7);
    stepSpring(driverBob, 141.0 * bob, dt, 141.0, 15.0, -3.4, 1.8);
}

// ANM-018
void resetSuspension() {
    roverY = axleHeight(roverX, roverPitch);
    for (int i = 0; i < 2; ++i) {
        auto& wheel = wheels[i];
        wheel = {};
        const double x = roverX + (i == 0 ? -1 : 1) * HalfAxle * std::cos(roverPitch);
        wheel.surface = wheelSurface(x);
        wheel.center = {x, wheel.surface.hubY};
        wheel.contacting = true;
        wheel.radius = wheelRadius;
    }
    driverLean = driverBob = {};
    brakeGlow = 0;
    updateChassis();
}

double wheelExpansion() {
    return (wheelRadius - WheelRadius) / (ExpandedWheelRadius - WheelRadius);
}

double wheelSpeedRatio() {
    return 1.0 - (1.0 - ExpandedSpeedRatio) * wheelExpansion();
}

// ANM-084
void toggleWheels() {
    if (screen == Screen::Playing) {
        wheelsExpanded = !wheelsExpanded;
        wheelRadiusBlocked = false;
    }
}

// ANM-085
void updateWheelRadius(double dt) {
    const double target = wheelsExpanded ? ExpandedWheelRadius : WheelRadius;
    const double previous = wheelRadius;
    const double step = (ExpandedWheelRadius - WheelRadius) * dt / WheelTransitionSeconds;
    wheelRadiusBlocked = false;
    if (previous == target) {
        return;
    }
    const double oldSupport = wheelSupport(roverX, roverPitch);
    wheelRadius += std::clamp(target - previous, -step, step);
    if (std::abs(wheelRadius - target) < 1e-8) {
        wheelRadius = target;
    }
    const double support = wheelSupport(roverX, roverPitch);
    if (!grounded) {
        if (wheelRadius > previous && support > roverY) {
            wheelRadius = previous;
            wheelRadiusBlocked = true;
        }
        return;
    }
    const double rise = support - oldSupport;
    const double clearance = chassis.position.y + rise - chassisFloor(chassis.position.x, chassis.pitch);
    if (std::abs(rise) > 2.5 * std::abs(wheelRadius - previous) || clearance < -0.1) {
        wheelRadius = previous;
        wheelRadiusBlocked = true;
    } else {
        roverY += rise;
    }
}

// ANM-086
bool blockedByBoulder(double x, double direction) {
    if (nearbyBoulder(x, 145.0) == -1) {
        return false;
    }
    double grade = roverPitch;
    axleHeight(x, grade);
    const double halfWidth = HalfAxle * std::cos(grade);
    const double climbLimit = 1.55 + 0.80 * wheelExpansion();
    double hubs[2];
    for (int i = 0; i < 2; ++i) {
        const double side = i == 0 ? -1.0 : 1.0;
        const WheelSurface surface = wheelSurface(x + side * halfWidth);
        const double rise = surface.hubY - wheels[i].center.y;
        if (surface.onBoulder && direction * surface.slope > climbLimit && rise > 0.00001) {
            return true;
        }
        hubs[i] = surface.hubY + RideHeight - wheels[i].spring.displacement;
    }
    const double bodyPitch = std::atan2(hubs[1] - hubs[0], 2.0 * halfWidth);
    const double bodyY = (hubs[0] + hubs[1]) * 0.5;
    const double currentY = 0.5 * (wheels[0].center.y + wheels[1].center.y -
                                    wheels[0].spring.displacement - wheels[1].spring.displacement) + RideHeight;
    const double allowedLift = std::max(SpringDroop, chassis.position.y - currentY + 0.05);
    return chassisFloor(x, bodyPitch) > bodyY + allowedLift;
}

// ANM-004
void moveHorizontally(double speed, double dt) {
    const double nextX = std::max(StartingX, roverX + speed * dt);
    const double direction = std::copysign(1.0, speed);
    if (nextX != roverX && blockedByBoulder(nextX, direction)) {
        double safe = roverX, blocked = nextX;
        for (int i = 0; i < 8; ++i) {
            const double middle = (safe + blocked) * 0.5;
            if (blockedByBoulder(middle, direction)) {
                blocked = middle;
            } else {
                safe = middle;
            }
        }
        roverX = safe;
        roverSpeed = 0.0;
    } else {
        roverX = nextX;
    }
    if (roverX == StartingX && roverSpeed < 0.0) {
        roverSpeed = 0.0;
    }
}

// ANM-087
void beginFlight(double speedX, double speedY, double spin) {
    const double bodyY = chassis.position.y - roverY;
    airBodyOffset = {bodyY * std::sin(roverPitch), bodyY * std::cos(roverPitch)};
    airBodyPitchOffset = chassis.pitch - roverPitch;
    airFlips = {};
    grounded = false;
    roverSpeed = speedX;
    verticalSpeed = speedY;
    angularSpeed = spin;
}

// ANM-115
bool moveCanyonEdge(double dt) {
    const double speedX = roverSpeed * std::cos(roverPitch);
    const double nextX = std::max(StartingX, roverX + speedX * dt);
    const bool left = roverX < (CanyonLeft + CanyonRight) * 0.5;
    const double edge = left ? CanyonLeft : CanyonRight;
    const double inward = left ? 1.0 : -1.0;
    const double reach = HalfAxle + wheelRadius;
    if (std::abs(roverX - edge) > reach + 4.0 && std::abs(nextX - edge) > reach + 4.0) return false;
    if (inward * speedX > 0.0 && inward * (nextX - edge) >= reach) {
        const double rise = (wheelSupport(nextX, roverPitch) - wheelSupport(roverX, roverPitch)) / dt;
        beginFlight(speedX, std::clamp(rise, -std::abs(roverSpeed), 0.0), 0.0);
        return true;
    }
    moveHorizontally(speedX, dt);
    roverPitch *= std::exp(-12.0 * dt);
    const double support = wheelSupport(roverX, roverPitch);
    roverY = settling ? std::max(support, roverY - (150.0 + std::abs(roverSpeed)) * dt) : support;
    settling = true;
    return true;
}

// ANM-005
void moveOnTerrain(double grade, double dt) {
    if (moveCanyonEdge(dt)) return;
    constexpr double sample = 10.0;
    const double height = axleHeight(roverX, grade);
    const double speedX = roverSpeed * std::cos(grade);

    if (std::abs(roverSpeed) >= TakeoffSpeed && !settling &&
        nearbyBoulder(roverX, HalfAxle + wheelRadius + sample) == -1 &&
        bridgeAt(roverX, HalfAxle + wheelRadius + sample) < 0) {
        double backPitch = grade, aheadPitch = grade;
        const double back = axleHeight(roverX - sample, backPitch);
        const double ahead = axleHeight(roverX + sample, aheadPitch);
        const double curvature = (ahead - 2 * height + back) / (sample * sample);
        const double gravity = gravityAt(roverX);
        if (curvature * speedX * speedX < -1.04 * gravity) {
            constexpr double lookahead = 0.10;
            const double release = std::clamp((-curvature * speedX * speedX - gravity) * 0.13, 0.0, 70.0);
            const double riseSpeed = (ahead - back) / (2 * sample) * speedX + release;
            const double speedRatio = std::min(1.0, std::abs(roverSpeed) / std::hypot(speedX, riseSpeed));
            const double launchX = speedX * speedRatio;
            const double launchY = riseSpeed * speedRatio;
            const double spin = std::clamp((aheadPitch - backPitch) / (2 * sample) * speedX, -0.45, 0.45);
            const double predictedY = roverY + launchY * lookahead - 0.5 * gravity * lookahead * lookahead;
            const double predictedPitch = roverPitch + spin * lookahead;
            const double nextY = roverY + launchY * dt - 0.5 * gravity * dt * dt;
            const bool liftsOff = launchY > 0.0 &&
                nextY > wheelSupport(roverX + launchX * dt, roverPitch + spin * dt) + 0.0001;
            if (liftsOff && predictedY > wheelSupport(roverX + launchX * lookahead, predictedPitch) + 0.45) {
                beginFlight(launchX, launchY, spin);
                return;
            }
        }
    }

    moveHorizontally(speedX, dt);
    const double nextHeight = axleHeight(roverX, grade);
    if (settling) {
        roverPitch += (grade - roverPitch) * (1.0 - std::exp(-12.0 * dt));
        const double support = wheelSupport(roverX, roverPitch);
        const double settleSpeed = 150.0 + std::abs(roverSpeed);
        roverY = std::max(support, roverY - settleSpeed * dt);
        if (std::abs(grade - roverPitch) <= 0.009 && roverY - support < 0.05) {
            roverPitch = grade;
            roverY = std::max(nextHeight, wheelSupport(roverX, roverPitch));
            settling = false;
        }
    } else {
        roverPitch = grade;
        roverY = nearbyBoulder(roverX, HalfAxle + wheelRadius) != -1 || bridgeAt(roverX, HalfAxle + wheelRadius) >= 0 ?
            std::max(nextHeight, wheelSupport(roverX, roverPitch)) : nextHeight;
        settling = false;
    }
}

// ANM-088
void startRocket() {
    if (screen != Screen::Playing || !grounded || rocketCooldown > 0.0 || rocketFlight || energy <= 0.0) {
        return;
    }
    rocketTime = RocketSeconds;
    rocketThrust = 0.0;
    rocketFlight = true;
    exhaustClock = 0.0;
}

double rocketIntensity() {
    if (!rocketFlight) return 0.0;
    const double gravity = gravityAt(roverX);
    const double throttle = std::clamp(rocketThrust / (gravity + RocketLiftAcceleration), 0.0, 1.0);
    const double elapsed = RocketSeconds - rocketTime;
    const double warmup = smoothRange(elapsed, 0.0, RocketWarmupSeconds);
    const double climb = 1.0 - smoothRange(elapsed, RocketAscentSeconds - 0.12, RocketAscentSeconds + 0.12);
    return warmup * (0.08 + (0.17 + 0.75 * climb) * throttle);
}

// ANM-096
double rocketLiftThrust(double elapsed, double gravity) {
    const double ramp = smoothRange(elapsed, 0.0, RocketWarmupSeconds) *
                        (1.0 - smoothRange(elapsed, RocketAscentSeconds - 0.14, RocketAscentSeconds));
    return (gravity + RocketLiftAcceleration * std::sqrt(gravity / MarsDrive.gravity)) * ramp;
}

void updateRocketThrust(double dt) {
    const double gravity = gravityAt(roverX);
    const double elapsed = RocketSeconds - rocketTime;
    double target = 0.0;
    if (elapsed < RocketAscentSeconds) {
        target = rocketLiftThrust(elapsed, gravity);
    } else if (!grounded) {
        const double pitch = airFlips.direction >= 0 ? airFlips.startPitch : roverPitch;
        const double support = std::max(wheelSupport(roverX, pitch), airborneBodyFloor(roverX, pitch));
        const double gap = std::max(0.0, roverY - support);
        if (gap < RocketMaxLandingRange) {
            const double ahead = std::max(StartingX, roverX + roverSpeed * 0.08);
            const double aheadSupport = std::max(wheelSupport(ahead, pitch), airborneBodyFloor(ahead, pitch));
            const double closingSpeed = (aheadSupport - support) / 0.08 - verticalSpeed;
            const double brakeDistance = (closingSpeed * std::abs(closingSpeed) -
                                          RocketLandingSpeed * RocketLandingSpeed) / 800.0;
            const double range = std::clamp(brakeDistance + 35.0, RocketLandingRange, RocketMaxLandingRange);
            const double safeSpeed = std::sqrt(RocketLandingSpeed * RocketLandingSpeed + 700.0 * gap);
            const double nearGround = 1.0 - smoothRange(gap, range * 0.65, range);
            target = nearGround * std::clamp(gravity + 12.0 * (closingSpeed - safeSpeed), 0.0, gravity + 550.0);
        }
    }
    rocketThrust += std::clamp(target - rocketThrust, -RocketThrustRate * dt, RocketThrustRate * dt);
}

// ANM-089
void launchRocket(double dt) {
    if (rocketThrust <= gravityAt(roverX) + 80.0 || RocketSeconds - rocketTime >= RocketAscentSeconds) return;
    double grade = roverPitch;
    axleHeight(roverX, grade);
    const double speedX = roverSpeed * std::cos(grade);
    const double support = wheelSupport(roverX, roverPitch);
    const double nextX = std::max(StartingX, roverX + speedX * dt);
    const double rise = (wheelSupport(nextX, roverPitch) - support) / dt;
    double deckSpeed = 0.0;
    for (const auto& wheel : wheels) {
        if (wheel.contacting) {
            deckSpeed = std::max(deckSpeed, bridgeDeckVelocity(wheel.surface.bridge, wheel.surface.contact.x));
        }
    }
    const double speedY = std::clamp(rise, -std::abs(roverSpeed), std::abs(roverSpeed)) + deckSpeed;
    roverY = std::max(roverY, support);
    beginFlight(speedX, speedY, 0.0);
}

// ANM-097
FlipMotion flipMotionAt(const FlipProgress& flip, double elapsed) {
    const double t = std::clamp(elapsed / FlipSeconds, 0.0, 1.0);
    const double turn = flip.direction == 0 ? -FullTurn : FullTurn;
    const double ease = t * t * (3.0 - 2.0 * t);
    const double inherited = flip.startSpin * FlipSeconds * t * (1.0 - t) * (1.0 - t);
    return {std::remainder(flip.startPitch + turn * ease + inherited, FullTurn),
            turn * 6.0 * t * (1.0 - t) / FlipSeconds + flip.startSpin * (1.0 - t) * (1.0 - 3.0 * t)};
}

// ANM-081
void trackFlipRotation(double time) {
    airFlips.elapsed = std::min(FlipSeconds, airFlips.elapsed + time);
    if (airFlips.elapsed >= FlipSeconds - 1e-9) {
        ++airFlips.completed[airFlips.direction];
        airFlips.direction = -1;
    }
}

// ANM-007
void landRover(bool successful = true) {
    const double courseSpeed = roverSpeed;
    const double halfWidth = HalfAxle * std::cos(roverPitch);
    const double rise = HalfAxle * std::sin(roverPitch);
    const double support = wheelSupport(roverX, roverPitch);
    roverY = successful ? support : std::max(roverY, support);
    const double cushion = roverY - support <= SpringBump * 0.45 ? roverY - support : 0.0;
    for (int i = 0; i < 2; ++i) {
        const double side = i == 0 ? -1.0 : 1.0;
        const WheelSurface surface = wheelSurface(roverX + side * halfWidth);
        if (roverY + side * rise - surface.hubY < ContactTolerance + cushion) {
            const double wheelVX = courseSpeed - side * rise * angularSpeed;
            const double wheelVY = verticalSpeed + side * halfWidth * angularSpeed;
            const double deckSpeed = bridgeDeckVelocity(surface.bridge, surface.contact.x);
            wheels[i].impact = std::max(0.0, (surface.slope * wheelVX - wheelVY + deckSpeed) / std::hypot(1.0, surface.slope));
        }
    }
    double grade = 0.0;
    axleHeight(roverX, grade);
    const double alongSlope = courseSpeed * std::cos(grade) + verticalSpeed * std::sin(grade);
    const double ratio = wheelSpeedRatio();
    const double forwardLimit = boostTime > 0.0 ? NitroSpeed * ratio : std::max(MarsDrive.forwardLimit * ratio, courseSpeed);
    roverSpeed = std::clamp(courseSpeed >= 0 ? std::max(0.0, alongSlope) : std::min(0.0, alongSlope),
                            -MaxBackwardSpeed * ratio, forwardLimit);
    if (!successful) {
        roverSpeed *= 0.66;
    }
    for (int direction = 0; direction < 2; ++direction) {
        const int count = airFlips.completed[direction];
        if (successful && count > 0) {
            score += static_cast<long long>(count) * FlipPoints;
            flipNotices[direction] = {count, FlipNoticeSeconds};
        }
    }
    airFlips = {};
    verticalSpeed = angularSpeed = 0.0;
    if (rocketFlight && RocketSeconds - rocketTime >= RocketAscentSeconds) {
        rocketTime = 0.0;
        rocketThrust = 0.0;
        rocketFlight = false;
        rocketCooldown = RocketCooldownSeconds;
    }
    grounded = true;
    settling = true;
}

// ANM-082
void crashRover(const char* reason = "ROVER CRASHED") {
    airFlips = {};
    roverSpeed = verticalSpeed = angularSpeed = boostTime = 0.0;
    rocketTime = rocketThrust = 0.0;
    rocketFlight = false;
    crashed = true;
    farthestDistance = std::max(farthestDistance, runDistance());
    bestDistance = std::max(bestDistance, farthestDistance);
    endRun(reason);
}

struct VerticalMotion {
    double displacement, velocity;
};

// ANM-094
VerticalMotion verticalMotion(double velocity, double gravity, double time, double thrust, double upLimit) {
    double acceleration = thrust - gravity;
    if (rocketFlight && acceleration > 0.0) {
        const double accelerating = std::min(time, std::max(0.0, (upLimit - velocity) / acceleration));
        return {velocity * time + acceleration * accelerating * (time - 0.5 * accelerating),
                velocity + acceleration * accelerating};
    }
    return {velocity * time + 0.5 * acceleration * time * time, velocity + acceleration * time};
}

// ANM-095
double rocketAirDrive(bool braking, bool accelerating, double speedX = roverSpeed) {
    if (!rocketFlight) return 0.0;
    if ((!braking && !accelerating) || energy <= 0.0) {
        return -0.22 * speedX;
    }
    const double speed = (braking ? -MaxBackwardSpeed : MarsDrive.forwardLimit) * RocketAirSpeedRatio;
    const double target = speed * wheelSpeedRatio();
    return std::clamp(6.0 * (target - speedX), -RocketAirAcceleration, RocketAirAcceleration);
}

// ANM-098
double ordinaryAirDrive(bool braking, bool accelerating, double speedX = roverSpeed) {
    if (energy <= 0.0 || (!braking && !accelerating)) return 0.0;
    const double thrust = MarsDrive.forwardThrust * OrdinaryAirDriveRatio;
    const double limit = (braking ? MaxBackwardSpeed : MarsDrive.forwardLimit) * wheelSpeedRatio();
    const double direction = braking ? -1.0 : 1.0;
    return direction * std::clamp(4.0 * (limit - direction * speedX), 0.0, thrust);
}

// ANM-099
bool canStartFlip(int direction) {
    if (screen != Screen::Playing || grounded || airFlips.direction >= 0 ||
        roverY - wheelSupport(roverX, roverPitch) < 24.0) return false;

    const FlipProgress planned = {direction, 0.0, roverPitch, angularSpeed};
    const bool braking = pedalHeld(brakeInput);
    const bool accelerating = !braking && pedalHeld(acceleratorInput);
    double x = roverX, y = roverY, vx = roverSpeed, vy = verticalSpeed;
    double thrust = rocketThrust;
    BridgeMotion forecast = bridgeMotion;
    if (bridgeAt(roverX, 700.0) != forecast.index) forecast = {};
    const double unloaded[BridgeSegments + 1] = {};
    constexpr int steps = int((FlipSeconds + FlipLandingMargin) / MaxStep) + 1;
    constexpr double step = (FlipSeconds + FlipLandingMargin) / steps;
    for (int i = 0; i < steps; ++i) {
        if (forecast.index >= 0) advanceBridge(forecast, unloaded, step);
        const double drive = rocketFlight ? rocketAirDrive(braking, accelerating, vx) :
                                           ordinaryAirDrive(braking, accelerating, vx);
        const double nextX = std::max(StartingX, x + vx * step + 0.5 * drive * step * step);
        const double gravity = gravityAt((x + nextX) * 0.5);
        const double target = rocketFlight ? rocketLiftThrust(RocketSeconds - rocketTime + i * step, gravityAt(x)) : 0.0;
        thrust += std::clamp(target - thrust, -RocketThrustRate * step, RocketThrustRate * step);
        const VerticalMotion motion = verticalMotion(vy, gravity, step, thrust,
                                                     MaxRocketUpSpeed * std::sqrt(gravity / MarsDrive.gravity));
        x = nextX;
        y += motion.displacement;
        vx += drive * step;
        if (x == StartingX && vx < 0.0) vx = 0.0;
        vy = motion.velocity;
        if ((i + 1) % 4 == 0 || i + 1 == steps) {
            const double time = (i + 1) * step;
            const double pitch = flipMotionAt(planned, time).pitch;
            const double wheelY = wheelSupport(x, pitch, &forecast);
            const double floor = std::max(wheelY, airborneBodyFloor(x, pitch, &forecast));
            if (y - floor < FlipClearance || (time < FlipSeconds && y - wheelY < 22.0) ||
                (canyonOpening(x) && y < CanyonBankY + FlipClearance)) return false;
        }
    }
    return true;
}

// ANM-100
void startFlip(int direction) {
    if (!canStartFlip(direction)) return;
    airFlips.direction = direction;
    airFlips.elapsed = 0.0;
    airFlips.startPitch = roverPitch;
    airFlips.startSpin = angularSpeed;
}

// ANM-006
void moveInAir(double airDrive, double dt) {
    const bool flipping = airFlips.direction >= 0;
    const double controlPitch = flipping ? airFlips.startPitch : roverPitch;
    const double clearance = roverY - wheelSupport(roverX, controlPitch);
    const double oldX = roverX, oldY = roverY, oldPitch = roverPitch;
    const double velocityX = roverSpeed, velocityY = verticalSpeed, oldSpin = angularSpeed;
    const double nextX = std::max(StartingX, oldX + velocityX * dt + 0.5 * airDrive * dt * dt);
    const double gravity = gravityAt((oldX + nextX) * 0.5);
    const double slopeSpeed = rocketFlight ? (wheelSupport(nextX, controlPitch) - (oldY - clearance)) / dt : 0.0;
    double upLimit = MaxRocketUpSpeed * std::sqrt(gravity / MarsDrive.gravity);
    if (rocketFlight && RocketSeconds - rocketTime < RocketAscentSeconds && clearance < 18.0) {
        const double extraLift = std::clamp(slopeSpeed + 65.0 - upLimit, 0.0, 105.0);
        upLimit += extraLift * (1.0 - smoothRange(clearance, 4.0, 18.0));
    }
    double torque = 0.0;
    if (flipping) {
        torque = 0.0;
    } else if (rocketFlight) {
        const double closingSpeed = slopeSpeed - velocityY;
        const double lookahead = closingSpeed > 0.0 ? std::clamp(clearance / std::max(70.0, closingSpeed), 0.0, 0.30) : 0.0;
        const double ahead = std::max(StartingX, oldX + velocityX * lookahead);
        double grade = oldPitch;
        axleHeight(ahead, grade);
        const double balanceRange = 115.0 + (velocityY < 0.0 ? std::min(65.0, -velocityY * 0.16) : 0.0);
        const double nearGround = 1.0 - smoothRange(clearance, 25.0, balanceRange);
        const double lean = std::clamp(velocityX * 0.00028 + airDrive * 0.00012, -0.14, 0.14);
        const double target = nearGround * grade + (1.0 - nearGround) * lean;
        const double error = std::remainder(target - oldPitch - airBodyPitchOffset, FullTurn);
        torque = 34.0 * error - 9.5 * oldSpin;
    } else {
        const double gap = std::max(0.0, oldY - std::max(wheelSupport(oldX, oldPitch), airborneBodyFloor(oldX, oldPitch)));
        const double landingTime = (velocityY + std::sqrt(velocityY * velocityY + 2.0 * gravity * gap)) / gravity;
        const double ahead = std::max(StartingX, oldX + velocityX * std::clamp(landingTime, 0.0, 0.65));
        const double grade = std::atan2(trackSurfaceY(ahead + HalfAxle) - trackSurfaceY(ahead - HalfAxle), AxleSeparation);
        const double error = std::remainder(grade - oldPitch - airBodyPitchOffset, FullTurn);
        const double landing = velocityY < 0.0 ? 1.0 - smoothRange(landingTime, 0.14, 1.0) : 0.0;
        torque = (0.8 + 13.0 * landing) * error - (1.0 + 3.8 * landing) * oldSpin;
    }
    const double spinLimit = rocketFlight ? 2.3 : MaxAirSpin;
    const double torqueLimit = rocketFlight ? 12.0 : AirPitchThrust;
    const double nextSpin = std::clamp(oldSpin + std::clamp(torque, -torqueLimit, torqueLimit) * dt,
                                      -spinLimit, spinLimit);
    const double spinChange = nextSpin - oldSpin;
    const auto placeAt = [&](double fraction) {
        const double time = fraction * dt;
        roverX = std::max(StartingX, oldX + velocityX * time + 0.5 * airDrive * time * time);
        roverY = oldY + verticalMotion(velocityY, gravity, time, rocketThrust, upLimit).displacement;
        roverPitch = flipping ? flipMotionAt(airFlips, airFlips.elapsed + time).pitch :
            std::remainder(oldPitch + (oldSpin + 0.5 * spinChange * fraction) * time, FullTurn);
    };
    const auto floorHeight = [&] {
        return std::max(wheelSupport(roverX, roverPitch), airborneBodyFloor(roverX, roverPitch));
    };

    placeAt(1.0);
    if (canyonOpening(roverX) && roverY < CanyonBankY - 10.0) {
        crashRover("FELL INTO THE CANYON");
        return;
    }
    const bool touched = roverY <= floorHeight();
    double fraction = 1.0;
    if (touched) {
        double clear = 0.0, contact = 1.0;
        for (int i = 0; i < 9; ++i) {
            const double middle = (clear + contact) * 0.5;
            placeAt(middle);
            if (roverY > floorHeight()) {
                clear = middle;
            } else {
                contact = middle;
            }
        }
        fraction = contact;
        placeAt(fraction);
    }
    const double contactTime = dt * fraction;
    roverSpeed = velocityX + airDrive * contactTime;
    verticalSpeed = verticalMotion(velocityY, gravity, contactTime, rocketThrust, upLimit).velocity;
    if (flipping) {
        angularSpeed = flipMotionAt(airFlips, airFlips.elapsed + contactTime).spin;
        trackFlipRotation(contactTime);
    } else {
        angularSpeed = oldSpin + spinChange * fraction;
    }
    if (roverX == StartingX && roverSpeed < 0.0) {
        roverSpeed = 0.0;
    }
    if (!touched) return;

    const double wheelY = wheelSupport(roverX, roverPitch);
    const double bodyY = airborneBodyFloor(roverX, roverPitch);
    double grade = 0.0;
    axleHeight(roverX, grade);
    const double bodyPitch = airborneChassis(roverX, roverY, roverPitch).pitch;
    const double difference = std::abs(std::remainder(bodyPitch - grade, FullTurn));
    const double floor = std::max(wheelY, bodyY);
    roverY = floor;
    const bool wheelsFirst = wheelY >= bodyY - 0.05;
    if (rocketFlight && !flipping && wheelsFirst && difference < LandingPitchTolerance &&
        RocketSeconds - rocketTime < RocketAscentSeconds &&
        bridgeAt(roverX, HalfAxle + wheelRadius) >= 0) {
        double deckSpeed = 0.0;
        const double halfWidth = HalfAxle * std::cos(roverPitch);
        const double rise = HalfAxle * std::sin(roverPitch);
        bool deckContact = false;
        for (double side : {-1.0, 1.0}) {
            const WheelSurface surface = wheelSurface(roverX + side * halfWidth);
            if (surface.bridge < 0 || roverY + side * rise - surface.hubY >= ContactTolerance) continue;
            deckContact = true;
            const double speed = bridgeDeckVelocity(surface.bridge, surface.contact.x);
            deckSpeed = std::max(deckSpeed, speed);
            if (speed > 0.0 && speed > verticalSpeed) applyBridgeImpact(surface, speed - verticalSpeed);
        }
        if (deckContact && deckSpeed > 0.0 && deckSpeed >= verticalSpeed) {
            verticalSpeed = deckSpeed;
            const double remainingTime = dt - contactTime;
            const VerticalMotion remaining = verticalMotion(verticalSpeed, gravity, remainingTime, rocketThrust, upLimit);
            const double nextY = roverY + std::max(0.0, remaining.displacement);
            const double advanceX = std::max(StartingX, roverX + roverSpeed * remainingTime +
                                             0.5 * airDrive * remainingTime * remainingTime);
            if (nextY >= std::max(wheelSupport(advanceX, roverPitch), airborneBodyFloor(advanceX, roverPitch))) {
                roverX = advanceX;
                roverSpeed += airDrive * remainingTime;
            }
            roverY = nextY;
            verticalSpeed = remaining.velocity;
            return;
        }
    }
    if (rocketFlight && verticalSpeed >= 0.0 && difference < 1.0 &&
        nearbyBoulder(roverX, 145.0) != -1 && std::abs(roverSpeed) > 0.01) {
        const double ahead = roverX + std::copysign(0.25, roverSpeed);
        const double aheadFloor = std::max(wheelSupport(ahead, roverPitch), airborneBodyFloor(ahead, roverPitch));
        if (aheadFloor > floor + 0.05) {
            roverSpeed = 0.0;
            const VerticalMotion remaining = verticalMotion(verticalSpeed, gravity, dt - contactTime, rocketThrust, upLimit);
            roverY += std::max(0.0, remaining.displacement);
            verticalSpeed = remaining.velocity;
            if (!flipping) angularSpeed *= std::exp(-7.5 * (dt - contactTime));
            return;
        }
    }
    const double normalImpact = std::max(0.0, roverSpeed * std::sin(grade) - verticalSpeed * std::cos(grade));
    const bool overturned = difference >= FullTurn * 0.25;
    const bool cushioned = difference <= LandingPitchTolerance && bodyY - wheelY <= SpringBump * 0.45;
    const bool severe = !wheelsFirst && !cushioned &&
                        (normalImpact > 440.0 || (difference > 1.20 && normalImpact > 250.0));
    if (overturned || severe) {
        crashRover(overturned ? "ROVER OVERTURNED" : "HARD LANDING IMPACT");
    } else {
        landRover(wheelsFirst && difference <= LandingPitchTolerance);
    }
}

// ANM-019
double tireDeflection(const SuspensionWheel& wheel) {
    return wheel.contacting ? std::clamp(0.30 + 0.086 * std::max(0.0, wheel.spring.displacement)
                                       + 0.004 * std::max(0.0, wheel.spring.velocity), 0.0, wheel.radius * 0.06) : 0.0;
}

// ANM-003
double applyGroundDrive(bool braking, bool boosting, double grade, double dt) {
    const double oldSpeed = roverSpeed;
    const bool powered = energy > 0.0;
    const bool forward = !braking && powered && pedalHeld(acceleratorInput);
    const bool serviceBrake = braking && (oldSpeed > 0.0 || !powered);
    double drive = 0.0;
    if (serviceBrake) {
        if (oldSpeed == 0.0) {
            return 0.0;
        }
    } else if (braking) {
        drive = -MarsDrive.forwardThrust * ReverseThrustRatio;
    } else if (forward) {
        drive = MarsDrive.forwardThrust;
    }
    if (boosting) {
        drive += NitroDrive;
    }

    const double reverseBrake = forward && oldSpeed < 0.0 ?
        std::max(0.0, 0.78 * MarsDrive.brakeForce - drive) : 0.0;
    const double brakeForce = serviceBrake ? -std::copysign(MarsDrive.brakeForce, oldSpeed) : reverseBrake;
    const double traction = groundTraction();
    const double acceleration = (drive + brakeForce) * traction - gravityAt(roverX) * std::sin(grade)
                              - MarsDrive.drag * oldSpeed;
    const double nextSpeed = oldSpeed + acceleration * dt;
    roverSpeed = std::copysign(std::max(0.0, std::abs(nextSpeed) - MarsDrive.rollingResistance * dt), nextSpeed);
    if ((serviceBrake && roverSpeed * oldSpeed <= 0.0) || (forward && oldSpeed < 0.0 && roverSpeed > 0.0)) {
        roverSpeed = 0.0;
    }
    const double ratio = wheelSpeedRatio();
    const double top = boosting ? NitroSpeed * ratio :
        std::max(MarsDrive.forwardLimit * ratio, oldSpeed - (wheelsExpanded ? 105.0 : 52.0) * dt);
    roverSpeed = std::clamp(roverSpeed, -MaxBackwardSpeed * ratio, top);
    return drive;
}

// ANM-002
void updateGame(double dt) {
    if (screen != Screen::Playing) {
        return;
    }
    updateBridge(dt);
    if (canyonOpening(roverX) && roverY < CanyonBankY - 10.0) {
        crashRover("FELL INTO THE CANYON");
        return;
    }
    const int underBridge = bridgeAt(roverX);
    if (underBridge >= 0 && roverY < bridgeDeckY(bridgeLayout(underBridge), roverX) - 8.0) {
        crashRover("FELL INTO THE CANYON");
        return;
    }
    updateWheelRadius(dt);
    rocketCooldown = std::max(0.0, rocketCooldown - dt);
    const bool assisted = rocketFlight;
    if (rocketFlight) updateRocketThrust(dt);
    const bool braking = pedalHeld(brakeInput);
    const bool accelerating = !braking && pedalHeld(acceleratorInput);
    const bool serviceBrake = grounded && ((braking && (roverSpeed > 0.5 || (energy <= 0.0 && roverSpeed < -0.5)))
                                               || (accelerating && energy > 0.0 && roverSpeed < -0.5));
    if (braking || energy <= 0.0) {
        boostTime = 0.0;
    }
    const bool boosting = boostTime > 0.0;
    if (boosting) {
        boostTime = std::max(0.0, boostTime - dt);
    } else {
        nitro = std::min(NitroCapacity, nitro + NitroRecharge * dt);
    }
    const double oldX = roverX;
    const double oldSpeed = roverSpeed;
    double grade = roverPitch;
    double drive = 0.0;
    double acceleration = 0.0;
    if (grounded && rocketFlight) {
        launchRocket(dt);
        if (grounded && RocketSeconds - rocketTime >= RocketAscentSeconds) {
            rocketFlight = false;
            rocketTime = rocketThrust = 0.0;
            rocketCooldown = RocketCooldownSeconds;
        }
    }
    if (grounded) {
        if (settling) {
            grade = 0.0;
            axleHeight(roverX, grade);
        }
        drive = applyGroundDrive(braking, boosting, grade, dt);
        acceleration = (roverSpeed - oldSpeed) / dt;
        moveOnTerrain(grade, dt);
    }
    const bool flew = !grounded;
    if (flew) {
        drive = rocketFlight ? rocketAirDrive(braking, accelerating) : ordinaryAirDrive(braking, accelerating);
        moveInAir(drive, dt);
        if (rocketFlight || (!grounded && drive != 0.0)) acceleration = (roverSpeed - oldSpeed) / dt;
        if (crashed) {
            updateSuspension(0.0, dt);
            return;
        }
    }
    if (roverX == StartingX && oldSpeed == 0.0 && roverSpeed == 0.0) {
        acceleration = 0.0;
    }
    const double dx = roverX - oldX;
    const double travel = flew ? dx : dx / std::cos(grade);
    if (travel != 0.0) {
        wheelRotation = std::remainder(wheelRotation - travel / wheelRadius, FullTurn);
    }
    updateSuspension(acceleration, dt);
    rocketTime = std::max(0.0, rocketTime - dt);
    updateExhaust(dt, rocketIntensity());
    const double slowing = serviceBrake ? -acceleration * std::copysign(1.0, oldSpeed) : 0.0;
    updateDust(dt, travel, acceleration, drive, smoothRange(slowing, 45, 380));
    brakeGlow += (double(serviceBrake) - brakeGlow) * (1.0 - std::exp(-19.0 * dt));
    if (roverX == StartingX && roverSpeed == 0.0 && drive < 0.0) {
        drive = 0.0;
    }
    if (assisted && !braking && !accelerating) drive = 0.0;
    updateArcade(dt, drive, oldX);

    updateCamera(dt);
}
