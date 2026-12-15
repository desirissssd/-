# Код керування


#!/usr/bin/env python3

from ev3dev2.motor import MoveTank, OUTPUT_A, OUTPUT_B, SpeedPercent
from ev3dev2.sensor.lego import ColorSensor, UltrasonicSensor, GyroSensor
from ev3dev2.sensor import INPUT_1, INPUT_2, INPUT_3
from ev3dev2.sound import Sound
import time


# =====================================
# МОТОРИ ТА ДАТЧИКИ
# =====================================

tank = MoveTank(OUTPUT_A, OUTPUT_B)

color = ColorSensor(INPUT_1)
us = UltrasonicSensor(INPUT_2)
gyro = GyroSensor(INPUT_3)

sound = Sound()


# =====================================
# НАЛАШТУВАННЯ
# =====================================

NEAR_DISTANCE = 20
STOP_OBSTACLE_DISTANCE = 9

BASE_SPEED = 27
SLOW_SPEED = 14

LEFT_SIGN = -1
GYRO_CORRECTION_SIGN = 1

TURN_ANGLE = 90

TURN_COOLDOWN = 0.8

ignore_obstacles_until = 0.0

turn_count = 0

blue_found = False
yellow_found = False
red_found = False

start_time = 0.0
last_diag = 0.0

desired_heading = 0.0

last_color_message = None
last_cube_triggered = None


# =====================================
# ЗЧИТУВАННЯ RGB
# =====================================

def read_rgb():

    r, g, b = color.rgb

    if max(r, g, b) > 255:
        r /= 4.0
        g /= 4.0
        b /= 4.0

    return r, g, b


# =====================================
# ВИЗНАЧЕННЯ КОЛЬОРУ
# =====================================

def detect_color():

    global last_diag

    r, g, b = read_rgb()

    now = time.time()

    if now - last_diag > 0.5:

        print(
            "RGB=(%.0f, %.0f, %.0f)"
            % (r, g, b)
        )

        last_diag = now

    # ЧЕРВОНИЙ КУБИК

    if (
        r > 90 and
        r > g * 1.45 and
        r > b * 1.45
    ):
        return "RED"

    # СИНІЙ КУБИК

    if (
        b > 70 and
        b > r * 1.35 and
        b > g * 1.15
    ):
        return "BLUE"

    # ЖОВТИЙ КУБИК

    if (
        r > 80 and
        g > 80 and
        b < r * 0.65 and
        b < g * 0.65
    ):
        return "YELLOW"

    # ЧОРНА СТІНА

    if max(r, g, b) < 35:
        return "BLACK"

    return "UNKNOWN"


# =====================================
# ПОВІДОМЛЕННЯ
# =====================================

def announce_color(found):

    global last_color_message

    if found == last_color_message:
        return

    if found == "BLUE":
        print("СИНІЙ КУБИК ЗНАЙДЕНО!")

    elif found == "YELLOW":
        print("ЖОВТИЙ КУБИК ЗНАЙДЕНО!")

    elif found == "RED":
        print("ЧЕРВОНИЙ КУБИК ЗНАЙДЕНО!")

    elif found == "BLACK":
        print("ЧОРНА СТІНА!")

    last_color_message = found


# =====================================
# ВИМІРЮВАННЯ ВІДСТАНІ
# =====================================

def get_distance():

    values = []

    for _ in range(3):

        d = us.distance_centimeters

        if 0 < d < 250:
            values.append(d)

        time.sleep(0.01)

    if not values:
        return 100

    values.sort()

    return values[len(values) // 2]


# =====================================
# РУХ ПО ПРЯМІЙ
# =====================================

def drive_straight(base_speed=24):

    err = desired_heading - gyro.angle

    if abs(err) < 1.2:
        err = 0

    correction = max(
        -8,
        min(
            8,
            err * 0.65 * GYRO_CORRECTION_SIGN
        )
    )

    left = max(
        8,
        min(36, base_speed + correction)
    )

    right = max(
        8,
        min(36, base_speed - correction)
    )

    tank.on(
        SpeedPercent(left),
        SpeedPercent(right)
    )


# =====================================
# ПЕРЕВІРКА ЧЕРВОНОГО КУБИКА
# =====================================

def check_red():

    global red_found

    if detect_color() == "RED":

        tank.off()

        red_found = True

        announce_color("RED")

        print("МІСІЮ ЗАВЕРШЕНО!")

        return True

    return False


# =====================================
# ПОВОРОТ НАЛІВО НА 90 ГРАДУСІВ
# =====================================

def turn_left():

    global desired_heading
    global ignore_obstacles_until
    global turn_count

    tank.off()

    time.sleep(0.1)

    turn_count += 1

    target = gyro.angle + LEFT_SIGN * TURN_ANGLE

    direction = LEFT_SIGN

    print("ПОВОРОТ НАЛІВО #%d" % turn_count)

    start = time.time()

    while (
        abs(target - gyro.angle) > 2.0
        and time.time() - start < 4.0
    ):

        if check_red():
            return True

        remaining = abs(target - gyro.angle)

        if remaining > 25:
            speed = 16
        else:
            speed = 8

        tank.on(
            SpeedPercent(speed * direction),
            SpeedPercent(-speed * direction)
        )

        time.sleep(0.01)

    tank.off()

    time.sleep(0.15)

    desired_heading = gyro.angle

    ignore_obstacles_until = time.time() + TURN_COOLDOWN

    print("ПОВОРОТ ЗАВЕРШЕНО. ЇДУ ПРЯМО!")

    return False


# =====================================
# ОБРОБКА КУБИКІВ
# =====================================

def avoid_cube(color_name):

    global blue_found
    global yellow_found

    if color_name == "BLUE":
        blue_found = True

    elif color_name == "YELLOW":
        yellow_found = True

    announce_color(color_name)

    return turn_left()


# =====================================
# ОБРОБКА СТІНИ
# =====================================

def avoid_wall():

    announce_color("BLACK")

    print("СТІНА БЛИЗЬКО! ПОВЕРТАЮ НАЛІВО!")

    return turn_left()


# =====================================
# ГОЛОВНА ПРОГРАМА
# =====================================

try:

    tank.off()

    time.sleep(0.6)

    gyro.reset()

    time.sleep(0.5)

    desired_heading = gyro.angle

    start_time = time.time()

    print("РОБОТ ПОЧАВ РУХ!")

    print("ПОЧАТКОВИЙ КУТ:", desired_heading)

    print("ШУКАЮ КУБИКИ...")


    while time.time() - start_time < 90:

        # -----------------------------
        # 1. ЗЧИТУВАННЯ КОЛЬОРУ
        # -----------------------------

        detected = detect_color()


        # -----------------------------
        # 2. ЧЕРВОНИЙ КУБИК
        # -----------------------------

        if detected == "RED":

            tank.off()

            red_found = True

            announce_color("RED")

            print("МІСІЮ ЗАВЕРШЕНО!")

            break


        # -----------------------------
        # 3. СИНІЙ І ЖОВТИЙ КУБИКИ
        # -----------------------------

        if detected in ("BLUE", "YELLOW"):

            if (
                detected != last_cube_triggered
                and time.time() >= ignore_obstacles_until
            ):

                last_cube_triggered = detected

                if avoid_cube(detected):
                    break

            else:

                drive_straight(base_speed=SLOW_SPEED)

            time.sleep(0.015)

            continue


        # -----------------------------
        # 4. СКИДАННЯ ПОПЕРЕДНЬОГО КОЛЬОРУ
        # -----------------------------

        last_cube_triggered = None


        # -----------------------------
        # 5. ЗАХИСТ ПІСЛЯ ПОВОРОТУ
        # -----------------------------

        if time.time() < ignore_obstacles_until:

            drive_straight(base_speed=SLOW_SPEED)

            time.sleep(0.015)

            continue


        # -----------------------------
        # 6. ПЕРЕВІРКА ВІДСТАНІ
        # -----------------------------

        distance = get_distance()


        # -----------------------------
        # 7. НАБЛИЖЕННЯ ДО ПЕРЕШКОДИ
        # -----------------------------

        if distance < NEAR_DISTANCE:

            drive_straight(base_speed=SLOW_SPEED)


            # -------------------------
            # 8. ПЕРЕШКОДА ДУЖЕ БЛИЗЬКО
            # -------------------------

            if distance < STOP_OBSTACLE_DISTANCE:

                tank.off()

                time.sleep(0.1)

                detected = detect_color()


                # ЧЕРВОНИЙ

                if detected == "RED":

                    red_found = True

                    announce_color("RED")

                    break


                # СИНІЙ

                if detected == "BLUE":

                    last_cube_triggered = "BLUE"

                    if avoid_cube("BLUE"):
                        break

                    continue


                # ЖОВТИЙ

                if detected == "YELLOW":

                    last_cube_triggered = "YELLOW"

                    if avoid_cube("YELLOW"):
                        break

                    continue


                # ЧОРНА СТІНА

                if detected == "BLACK":

                    if avoid_wall():
                        break

                else:

                    print("НЕВІДОМА ПЕРЕШКОДА!")

                    if turn_left():
                        break

                continue


        # -----------------------------
        # 9. ЗВИЧАЙНИЙ РУХ
        # -----------------------------

        else:

            drive_straight(base_speed=BASE_SPEED)


        time.sleep(0.015)


finally:

    tank.off()


# =====================================
# РЕЗУЛЬТАТ МІСІЇ
# =====================================

elapsed = time.time() - start_time

print("ЧАС РОБОТИ: %.1f с" % elapsed)

print("КІЛЬКІСТЬ ПОВОРОТІВ:", turn_count)


if red_found:

    print("ЧЕРВОНИЙ КУБИК ЗНАЙДЕНО!")

    

    time.sleep(0.2)

   

elif elapsed >= 90:

    print("ЧАС ВИЙШОВ!")


else:

    print("ПРОГРАМУ ЗАВЕРШЕНО")

    print("Синій знайдено:", blue_found)

    print("Жовтий знайдено:", yellow_found)

