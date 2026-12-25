// LSR1 enclosure — 110 x 50 x 50 mm
// Units: millimetres.  FDM-friendly: printable open-side-up, no supports.
//
// Coordinate system:
//   X = length (0 front / sensor end, 110 rear / USB end)
//   Y = width  (0 left, 50 right)
//   Z = height (0 bottom, 50 top of lid)
//
// Hardware assumed (verified against the common VCC-GND YD-ESP32-S3 board
// and the common 33.4 x 10.2 mm VL53L8CX breakout):
//   ESP32-S3 : 57.15 x 27.94 mm PCB, component side up, antenna to the front,
//              USB-C ports facing the rear wall.
//   VL53L8CX : 33.4 x 10.2 mm PCB, long axis along Y, lens facing front (-X),
//              two mounting holes 28 mm apart (y = 11 and 39, z = 28).
//
// Set part=1 (base) or part=2 (lid) on the OpenSCAD command line to export
// that part (see export stl/*.stl).

$fn = 64;

part = 0;   // 0 = assembled preview, 1 = base, 2 = lid, 3 = assembly with mockup parts

L = 110;
W = 50;
H = 50;

wall = 2.4;
floor_t = 2.4;
lid_t = 2.4;
base_h = H - lid_t;   // 47.6
corner_r = 6;

// ---------------------------------------------------------------------
// Small geometry helpers
// ---------------------------------------------------------------------
module rrect(w, h, r) {
    hull() {
        for (sx = [-1, 1])
            for (sy = [-1, 1])
                translate([sx * (w / 2 - r), sy * (h / 2 - r)])
                    circle(r = r);
    }
}

module rrect_at(cx, cy, w, h, r) {
    translate([cx, cy]) rrect(w, h, r);
}

// Rounded rectangular plate/block in XY, from z0 to z1.
module rr_block(cx, cy, w, h, r, z0, z1) {
    translate([0, 0, z0])
        linear_extrude(height = z1 - z0)
            rrect_at(cx, cy, w, h, r);
}

// Rounded rectangular opening in a YZ plane, extruded along X.
// x0 is the start of the cut (extend beyond the wall for a clean boolean).
module slot_x(x0, length, yc, zc, w, h, r) {
    dy = w / 2 - r;
    dz = h / 2 - r;
    hull() {
        for (sy = [-1, 1])
            for (sz = [-1, 1])
                translate([x0, yc + sy * dy, zc + sz * dz])
                    rotate([0, 90, 0]) cylinder(h = length, r = r);
    }
}

// Rounded slot in the XY plane through the lid (extruded along Z).
module slot_z(xc, yc, length, width, r, z0, z1) {
    dx = length / 2 - r;
    hull() {
        for (sx = [-1, 1])
            translate([xc + sx * dx, yc, z0]) cylinder(h = z1 - z0, r = r);
    }
}

// ---------------------------------------------------------------------
// Shared dimensions for the electronics
// ---------------------------------------------------------------------
pcb_cx = 75.5;
pcb_cy = 25.0;
pcb_l = 57.15;
pcb_w = 27.94;
fit = 0.30;             // clearance per side around the ESP32 PCB

seat_z = 4.8;           // top of the support ledge under the ESP32 PCB
cradle_top = 6.8;       // locating rim ends just above the PCB (top = 6.4)
cradle_margin = 2.0;    // outer margin of the locating cradle
cradle_r = 2.8;

// The cradle's rear is opened up so a USB-C plug can enter the two sockets.
relief_x0 = 101.0;
relief_y0 = 11.5;
relief_y1 = 38.5;
relief_z1 = 7.2;

// VL53L8CX mounting (33.4 x 10.2 mm board, hole pitch 28 mm)
sensor_hole_y = [11.0, 39.0];
sensor_hole_z = 28.0;
sensor_front_x = 4.8;   // front (lens-side) face of the sensor PCB
sensor_back_x = 6.4;    // rear face (PCB thickness 1.6)
sensor_bottom_z = 22.9;
sensor_top_z = 33.1;

// ---------------------------------------------------------------------
// BASE
// ---------------------------------------------------------------------
screw_xy = [[6, 4.5], [104, 4.5], [6, 45.5], [104, 45.5]];
boss_r = 3.1;
boss_pilot_r = 1.4;       // for M3 self-tapping screws
boss_pilot_depth = 9.6;   // use M3 x 12

module base_shell() {
    difference() {
        linear_extrude(height = base_h)
            rrect_at(L / 2, W / 2, L, W, corner_r);
        translate([0, 0, floor_t])
            linear_extrude(height = base_h - floor_t + 1)
                rrect_at(L / 2, W / 2, L - 2 * wall, W - 2 * wall, corner_r - wall);
    }
}

module screw_pillars() {
    for (p = screw_xy)
        translate([p[0], p[1], floor_t])
            cylinder(h = base_h - floor_t, r = boss_r);
}

// Open-topped locating cradle for the ESP32-S3 dev board.  It uses the
// board outline only (no PCB screw holes), so it also works with the
// common hole-less YD-ESP32-S3 board.  A 2 mm support ledge carries the
// PCB, while the 1.7 mm rim locates it laterally.
module esp32_cradle() {
    difference() {
        union() {
            rr_block(pcb_cx, pcb_cy, pcb_l + 2 * cradle_margin,
                     pcb_w + 2 * cradle_margin, cradle_r, floor_t, cradle_top);
        }
        // hollow below the support ledge
        translate([0, 0, floor_t - 0.1])
            linear_extrude(height = seat_z - floor_t + 0.2)
                rrect_at(pcb_cx, pcb_cy, pcb_l - 4, pcb_w - 4, 1.0);
        // shallow locating pocket; bottom of this cut is the PCB seat
        translate([0, 0, seat_z])
            linear_extrude(height = cradle_top - seat_z + 1)
                rrect_at(pcb_cx, pcb_cy, pcb_l + 2 * fit, pcb_w + 2 * fit, 1.0);
        // open the rear side for the USB-C plugs and their overmoulds
        translate([relief_x0, relief_y0, floor_t + 0.01])
            cube([(L - wall) - relief_x0, relief_y1 - relief_y0,
                  relief_z1 - (floor_t + 0.01)]);
    }
}

// Two vertical front towers, part of the front wall, carry the sensor PCB.
// Each has an M2 self-tapping pilot hole along X.  The shelf below the
// board makes it easy to position the sensor before fitting the screws.
module sensor_mount() {
    union() {
        for (y = sensor_hole_y)
            translate([wall, y - 2.5, floor_t])
                cube([sensor_front_x - wall, 5.0, 31.0 - floor_t]);
        // support shelf under the sensor (top 0.1 mm below the PCB)
        translate([wall, 13.4, 21.4])
            cube([3.8, 23.2, 1.4]);
    }
}

// Small comb for the five sensor wires (VIN, GND, SDA, SCL, LPn).
// Open-top round-bottom channels; it sits on the floor in the clear
// front wiring bay.
module wire_comb() {
    difference() {
        translate([12, 15.5, floor_t])
            cube([12, 19, 6.2 - floor_t]);
        for (i = [-2 : 2]) {
            y = 25 + i * 3.2;
            translate([11, y, 5.25])
                rotate([0, 90, 0]) cylinder(h = 14, r = 1.4);
            translate([11, y - 1.4, 5.25])
                cube([14, 2.8, 2.0]);
        }
    }
}

module base_printed() {
    difference() {
        union() {
            base_shell();
            screw_pillars();
            esp32_cradle();
            sensor_mount();
            wire_comb();
        }

        // M3 self-tapping pilot holes in the four corner pillars
        for (p = screw_xy)
            translate([p[0], p[1], base_h - boss_pilot_depth])
                cylinder(h = boss_pilot_depth + 1, r = boss_pilot_r);

        // M2 pilot holes into the sensor towers (axis X, blind from the inside)
        for (y = sensor_hole_y)
            translate([0.9, y, sensor_hole_z])
                rotate([0, 90, 0]) cylinder(h = 4.0, r = 0.9);

        // Front optical window: a rounded horizontal slot, plus a shallow
        // 0.9 mm decorative/recessed lip on the outside face.
        slot_x(-1, 1.9, 25, 28, 22, 12.5, 5.5);
        slot_x(-1, wall + 2, 25, 28, 18, 8.5, 4.25);

        // Two rear USB-C openings (one per port) aligned with the board.
        // Connector shells are ~7.3 mm wide, centred at y = 18.4 / 30.25.
        slot_x(L - wall - 1, wall + 2, 18.4, 7.5, 10.4, 9.0, 3.5);
        slot_x(L - wall - 1, wall + 2, 30.25, 7.5, 10.4, 9.0, 3.5);
    }
}

// ---------------------------------------------------------------------
// LID  (local coordinates: z = 0 .. lid_t; exported bottom faces at z=0)
// ---------------------------------------------------------------------
button_xy = [[69.8, 30.2], [75.0, 30.2]];   // RST, BOOT (measured from board photo)
led_xy = [84.8, 20.0];                     // onboard WS2812 (GPIO48)
lid_hole_r = 1.7;
lid_cs_r = 3.0;
lid_cs_depth = 1.2;

module lid_printed() {
    difference() {
        linear_extrude(height = lid_t)
            rrect_at(L / 2, W / 2, L, W, corner_r);

        // screw clearance holes + flat-head countersinks
        for (p = screw_xy) {
            translate([p[0], p[1], -0.1])
                cylinder(h = lid_t + 0.2, r = lid_hole_r);
            translate([p[0], p[1], lid_t - lid_cs_depth])
                cylinder(h = lid_cs_depth + 0.1, r1 = lid_hole_r, r2 = lid_cs_r);
        }

        // pinholes to press the small RST / BOOT buttons with a pen tip
        for (p = button_xy)
            translate([p[0], p[1], -1])
                cylinder(h = lid_t + 2, r = 2.1);

        // light window for the onboard RGB LED
        translate([led_xy[0], led_xy[1], -1])
            cylinder(h = lid_t + 2, r = 2.1);

        // four slim ventilation slots above the ESP32 bay
        for (y = [14.5, 19.0, 23.5, 28.0, 32.5])
            slot_z(94, y, 12, 2.4, 1.2, -1, lid_t + 1);
    }
}

// Optional simple footprint guides shown only in the assembly preview.
// Not included in either STL.
module mockup_parts() {
    // ESP32 PCB (slightly ghosted colour)
    color([0.05, 0.2, 0.45])
        translate([pcb_cx - pcb_l / 2, pcb_cy - pcb_w / 2, seat_z + 0.02])
            cube([pcb_l, pcb_w, 1.6]);
    // VL53L8CX PCB
    color([0.6, 0.08, 0.08])
        translate([sensor_front_x, 25 - 16.7, sensor_hole_z - 5.1])
            cube([1.6, 33.4, 10.2]);
}

// ---------------------------------------------------------------------
// Part selector / assembled preview
// ---------------------------------------------------------------------
if (part == 1) {
    base_printed();
} else if (part == 2) {
    lid_printed();
} else if (part == 4) {
    // internal-layout preview: base plus simplified ESP32 / ToF footprints
    color([0.55, 0.57, 0.60]) base_printed();
    mockup_parts();
} else if (part == 5) {
    // exploded preview
    color([0.55, 0.57, 0.60]) base_printed();
    mockup_parts();
    color([0.20, 0.50, 0.85])
        translate([0, 0, base_h + 28]) lid_printed();
} else {
    color([0.55, 0.57, 0.60])
        base_printed();
    color([0.20, 0.50, 0.85])
        translate([0, 0, base_h]) lid_printed();
    if (part == 3)
        mockup_parts();
}
