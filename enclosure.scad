// Breathing Guide — Modular Standalone White PLA Diffuser + Optional Case
//
// Usage in OpenSCAD:
//   Set `part` below, press F6 (Render), and export STL.
//   Every individual part is auto-oriented flat on Z=0 for ZERO-SUPPORT FDM printing.
//
// Recommended Print Settings (White PLA for diffuser; any color for optional case):
//   - Layer height: 0.20 mm
//   - Diffuser top face: 100% monotonic rectilinear infill (1.0 mm = 5 layers)
//   - Supports: NONE
//   - Printer tolerance: `fdm_tol = 0.25` works on budget printers out of the box;
//                        tighten to `0.20` for a tuned Prusa MK4S if desired.

// ==================== EXPORT SELECTOR ====================
part = "diffuser";   // Options: "diffuser", "case_top", "case_base", "assembly"

// ==================== USER PARAMETERS ====================
// FDM printer radial clearance (mm)
fdm_tol       = 0.25;   // 0.20 = tuned Prusa MK4S | 0.25-0.30 = budget FDM
rib_interf    = 0.10;   // Radial crush-rib interference beyond fdm_tol for snug retention

// Stemedu 12-Bit WS2812B Ring (mm)
ring_od       = 37.0;
ring_id       = 23.0;
ring_h        = 3.2;

// Diffuser optical geometry (mm)
diff_face_t   = 1.0;    // 1.0 mm white PLA = 5 layers @ 0.20 mm
diff_air_gap  = 8.0;    // ~1.0x LED pitch: hides hotspots while keeping bilateral bloom crisp
diff_wall     = 2.4;    // Side wall thickness
diff_skirt_h  = 3.5;    // Fully encloses 3.2 mm Stemedu ring PCB + rear solder pads
halo_reveal   = 2.5;    // How proud the diffuser sits above the optional case

// Optional Case electronics dimensions (from verified parts)
pcb_w         = 40.0;   // Rindion 4x6 cm perfboard width
pcb_l         = 60.0;   // Rindion 4x6 cm perfboard length
pcb_h         = 1.6;
pcb_hole_inset = 2.0;   // Standard 4x6 cm FR-4 M2 corner hole inset (36x56 mm pitch; verify with calipers)
pcb_y_center  = 8.0;    // Shifted -2 mm toward front for 2.95 mm rear USB cable bend clearance
pcb_standoff  = 8.5;    // Clears 6.0 mm CR2032 holder + 2.5 mm for clipped through-hole solder pins

batt_l        = 34.1;   // AEDIKO 1x CR2032 holder with ON/OFF switch
batt_w        = 23.9;
batt_h        = 6.0;
batt_sw_x_off = 10.0;   // Offset of AEDIKO slide switch from center (set 0 if centered; measure your batch)

pot_bushing_d = 7.3;    // Taiss WH148 M7 thread + clearance (6.5 mm thread clears 2.8 mm wall cleanly)
pot_body_d    = 17.0;   // 16 mm body + margin (~10 mm internal depth, 14 mm shaft-to-lug-tip)
case_wall     = 2.8;    // Opaque side walls (blocks light bleed in white PLA)
base_t        = 2.4;    // Base plate thickness
case_inner_h  = 30.0;   // Generous Z headroom: clears 8.5mm standoffs + 1.6mm PCB + 11mm 100uF cap under diffuser sleeve
corner_r      = 8.0;

// Optional features (Iteration 1: omitted for zero-extra-parts build; flip to true if adding)
tilt_angle    = 0;      // 0 = flat bedside pebble; 25 = angled desk face (case_base + catch-lip wedge)
add_btn_hole  = false;  // Optional PB1 6x6 mm tactile button (3.8 mm actuator bore w/ 0.4 mm knock-out + internal pocket)
add_motor_pkt = false;  // Optional PB3 10.5 mm coin vibration motor pocket (with radial wire slot)

$fn = 72;

// ==================== DERIVED DIMENSIONS ====================
diff_inner_d   = ring_od + 2 * fdm_tol;
diff_od        = diff_inner_d + 2 * diff_wall;             // 42.3 mm
diff_total_h   = diff_face_t + diff_air_gap + diff_skirt_h; // 12.5 mm
rib_proud      = fdm_tol + rib_interf;                     // 0.35 mm -> 0.10 mm radial crush

case_inner_w   = max(pcb_w + 10.0, diff_od + 7.7);         // 50.0 mm (5 mm wire channels on each side of PCB)
case_inner_l   = max(pcb_l + 26.0, 86.0);                  // 86.0 mm (60 mm PCB zone + 23 mm pot bay + 3 mm margin)
case_outer_w   = case_inner_w + 2 * case_wall;             // 55.6 mm
case_outer_l   = case_inner_l + 2 * case_wall;             // 91.6 mm
lip_h          = 3.0;                                      // Stepped light-trap press-fit lip

// Ring center in case_top local coords (flips around X -> Y_asm = +14.0 mm over PCB/battery)
ring_y_off     = -14.0;

// ==================== HELPERS ====================
module rounded_box_2d(w, l, r) {
    offset(r = r) offset(delta = -r)
        square([w, l], center = true);
}

module crush_ribs_ring(d, h, count = 3, rib_w = 1.2, proud = 0.35, inward = true) {
    for (i = [0 : count - 1]) {
        rotate([0, 0, i * (360 / count) + 45])
            // Overlap 0.3 mm into parent wall for clean single-volume CSG union
            translate([inward ? (d / 2 - proud / 2 + 0.15) : (d / 2 + proud / 2 - 0.15), 0, h / 2])
                cube([proud + 0.3, rib_w, h], center = true);
    }
}

// ==================== PART 1: STANDALONE / DROP-IN DIFFUSER ====================
// Printed FACE-DOWN on Z=0 for a smooth/textured optical surface and zero supports.
module diffuser_cap() {
    difference() {
        union() {
            // Outer body with 45-deg top chamfer (at Z=0 when face-down)
            cylinder(d1 = diff_od - 1.2, d2 = diff_od, h = 0.6);
            translate([0, 0, 0.6])
                cylinder(d = diff_od, h = diff_total_h - 0.6);
        }

        // Optical air-gap bore: ring_od - 1.2 = 35.8 mm clears 5050 LED outer corners (35.36 mm)
        // while leaving a 0.6 mm radial stop ledge for the outer PCB rim.
        translate([0, 0, diff_face_t])
            cylinder(d = ring_od - 1.2, h = diff_air_gap + 0.2);

        // Lower PCB retention skirt cavity (3.5 mm deep -> fully encloses 3.2 mm Stemedu ring)
        translate([0, 0, diff_face_t + diff_air_gap])
            cylinder(d = diff_inner_d, h = diff_skirt_h + 0.2);

        // 0.5 mm lead-in chamfer at skirt mouth (defeats elephant's foot)
        translate([0, 0, diff_total_h - 0.5])
            cylinder(d1 = diff_inner_d, d2 = diff_inner_d + 1.0, h = 0.6);

        // Standalone wire exit U-notch (6 mm wide x 3.2 mm tall)
        translate([0, diff_od / 2, diff_total_h - 1.6])
            cube([6.0, diff_wall * 3, 3.4], center = true);
    }

    // 3 micro crush ribs inside PCB skirt for rattle-free press fit on the 37.0 mm Stemedu ring
    translate([0, 0, diff_face_t + diff_air_gap + 0.2])
        crush_ribs_ring(diff_inner_d, diff_skirt_h - 0.8, count = 3, rib_w = 1.2, proud = rib_proud, inward = true);
}

// ==================== PART 2: OPTIONAL CASE TOP SHELL ====================
// Printed TOP-DOWN (Z=0 is top bezel face) for zero supports.
// Upright transform: translate([0, 0, shell_h + base_t]) rotate([180, 0, 0]) -> Y_asm = -y, Z_asm = shell_h + base_t - z.
module case_top_shell() {
    socket_d     = diff_od + 2 * fdm_tol;
    socket_depth = diff_total_h - halo_reveal; // 10.0 mm -> drops to Z_asm = 25.2 mm (12.7 mm above PCB top!)
    shell_h      = case_inner_h + case_wall;   // 32.8 mm

    // Dedicated WH148 potentiometer bay: local Y = +31 -> upright Y_asm = -31 mm (clear of PCB at Y = -20..+40)
    // Local Z = case_wall + 11.5 = 14.3 mm -> upright Z_asm = 20.9 mm (11.5 mm above shaft, 18.5 mm below for lugs!)
    pot_y = 31.0;
    pot_z = case_wall + 11.5;

    difference() {
        // Outer rounded shell
        linear_extrude(height = shell_h)
            rounded_box_2d(case_outer_w, case_outer_l, corner_r);

        // Main internal electronics cavity
        translate([0, 0, case_wall])
            linear_extrude(height = case_inner_h + 0.2)
                rounded_box_2d(case_inner_w, case_inner_l, max(2, corner_r - case_wall));

        // Drop-in diffuser socket bore (through top face)
        translate([0, ring_y_off, -0.1])
            cylinder(d = socket_d, h = socket_depth + 0.2);

        // WH148 potentiometer mounting hole (M7 = 7.3 mm) on +X wall
        translate([case_outer_w / 2, pot_y, pot_z])
            rotate([0, 90, 0])
                cylinder(d = pot_bushing_d, h = case_wall * 3, center = true);

        // WH148 anti-rotation pin recess at 9 o'clock (viewed from outside +X):
        // local Y = pot_y + 7.5 = +38.5 -> upright Y_asm = -38.5 mm so solder lugs point DOWN (-Z).
        translate([case_inner_w / 2 + 0.8, pot_y + 7.5, pot_z])
            rotate([0, 90, 0])
                cylinder(d = 3.0, h = 2.0, center = true);

        // Optional PB1 6x6 mm tactile button on -X wall:
        // 3.8 mm actuator hole with exact 0.4 mm outer knock-out skin + internal 6.4x6.4 mm retention recess.
        if (add_btn_hole) {
            // Actuator bore stops 0.4 mm short of outer face (-case_outer_w/2)
            translate([-(case_inner_w / 2 + (case_wall - 0.4) / 2), pot_y, pot_z])
                rotate([0, 90, 0])
                    cylinder(d = 3.8, h = case_wall - 0.4 + 0.2, center = true);
            // Internal 6.4x6.4 mm stepped switch body pocket (1.4 mm deep into inner wall)
            translate([-(case_inner_w / 2 + 0.7), pot_y, pot_z])
                cube([1.6, 6.4, 6.4], center = true);
        }

        // Rear universal USB power cable U-slot (4.4 x 4.4 mm):
        // Local -Y wall (-case_outer_l/2) flips to upright +Y_asm REAR wall!
        translate([0, -case_outer_l / 2, shell_h - 2.2])
            cube([4.4, case_wall * 3, 4.6], center = true);
    }

    // Internal diffuser socket sleeve (traps 100% of side light bleed)
    difference() {
        translate([0, ring_y_off, case_wall - 0.2])
            cylinder(d = socket_d + 3.2, h = socket_depth - case_wall + 0.2);
        translate([0, ring_y_off, case_wall - 0.3])
            cylinder(d = socket_d, h = socket_depth - case_wall + 0.5);
        // Wire pass-through slot at bottom of internal sleeve (aligned with diffuser wire notch)
        translate([0, ring_y_off + socket_d / 2, socket_depth - 2.0])
            cube([8.0, 5.0, 4.4], center = true);
    }

    // Crush ribs inside diffuser socket so standalone diffuser seats snugly
    translate([0, ring_y_off, case_wall + 1.0])
        crush_ribs_ring(socket_d, socket_depth - case_wall - 2.0, count = 3, rib_w = 1.2, proud = rib_proud, inward = true);
}

// ==================== PART 3: OPTIONAL CASE BASE TRAY ====================
// Printed FLAT on Z=0 for zero supports.
module case_base_tray() {
    lip_w  = case_inner_w - 2 * fdm_tol;
    lip_l  = case_inner_l - 2 * fdm_tol;
    lip_r  = max(2, corner_r - case_wall - fdm_tol);

    union() {
        difference() {
            union() {
                // Base plate
                linear_extrude(height = base_t)
                    rounded_box_2d(case_outer_w, case_outer_l, corner_r);

                // Stepped friction press-fit lip (3.0 mm tall, light-trap seam, 0.2 mm overlap into base)
                translate([0, 0, base_t - 0.2])
                    difference() {
                        linear_extrude(height = lip_h + 0.2)
                            rounded_box_2d(lip_w, lip_l, lip_r);
                        translate([0, 0, -0.1])
                            linear_extrude(height = lip_h + 0.4)
                                rounded_box_2d(lip_w - 3.6, lip_l - 3.6, max(1, lip_r - 1.8));
                    }
            }

            // Matching rear USB cable notch completely through +Y press-fit lip so cable passes cleanly
            translate([0, lip_l / 2, base_t + lip_h / 2 + 0.2])
                cube([4.8, 6.0, lip_h + 1.0], center = true);

            // Bottom slide-switch access cutout for AEDIKO CR2032 holder (14 x 10 mm finger slot; clamped clear of +X rail)
            sw_x = min(batt_sw_x_off, batt_l / 2 - 7.5);
            translate([sw_x, 18.0, base_t / 2])
                cube([14.0, 10.0, base_t + 1.0], center = true);
        }

        // Crush ribs around outer press-fit lip (true 0.10 mm radial interference; split on +Y to clear USB notch)
        for (sx = [-1, 1])
            translate([sx * (lip_w / 2), 0, base_t + lip_h / 2])
                cube([rib_proud * 2, 4.0, lip_h - 0.6], center = true);
        translate([0, -(lip_l / 2), base_t + lip_h / 2])
            cube([4.0, rib_proud * 2, lip_h - 0.6], center = true);
        for (sx = [-1, 1])
            translate([sx * 12.0, lip_l / 2, base_t + lip_h / 2])
                cube([4.0, rib_proud * 2, lip_h - 0.6], center = true);

        // AEDIKO 1x CR2032 Holder retention rails (34.1 x 23.9 mm pocket at Y = +18)
        // -X rail split with a 6 mm central gap so the pre-soldered red/black leads exit cleanly
        batt_y = 18.0;
        translate([batt_l / 2 + fdm_tol + 0.8, batt_y, base_t + 2.1])
            cube([1.6, batt_w - 4.0, 4.6], center = true);
        for (sy = [-1, 1])
            translate([-(batt_l / 2 + fdm_tol + 0.8), batt_y + sy * 6.5, base_t + 2.1])
                cube([1.6, 6.5, 4.6], center = true);
        for (sy = [-1, 1])
            translate([0, batt_y + sy * (batt_w / 2 + fdm_tol + 0.8), base_t + 2.1])
                cube([batt_l - 6.0, 1.6, 4.6], center = true);

        // Rindion 4x6 cm Perfboard corner support posts (Y = -22..+38 -> 2.95 mm rear USB bend corridor & clear of pot bay)
        // 8.5 mm tall (2.5 mm solder clearance over 6 mm CR2032) + 1.7 mm chamfered alignment pins for 2 mm corner holes
        for (sx = [-1, 1], sy = [-1, 1]) {
            px = sx * (pcb_w / 2 - pcb_hole_inset);
            py = pcb_y_center + sy * (pcb_l / 2 - pcb_hole_inset);
            translate([px, py, base_t + pcb_standoff / 2 - 0.1])
                cylinder(d = 3.8, h = pcb_standoff + 0.2, center = true);
            translate([px, py, base_t + pcb_standoff - 0.1])
                cylinder(d = 1.7, h = 1.7);
            translate([px, py, base_t + pcb_standoff + 1.6])
                cylinder(d1 = 1.7, d2 = 1.1, h = 0.4);
        }

        // Optional 10.5 mm coin vibration motor ring pocket (front-left bay) with radial wire-exit slot
        if (add_motor_pkt) {
            translate([-12.0, -31.0, base_t - 0.2])
                difference() {
                    cylinder(d = 13.5, h = 3.4);
                    translate([0, 0, -0.1])
                        cylinder(d = 10.5 + 2 * fdm_tol, h = 3.6);
                    // 3.5 mm radial wire-exit slot on +Y side
                    translate([0, 6.0, 1.8])
                        cube([3.5, 5.0, 3.8], center = true);
                }
        }
    }
}

// ==================== OPTIONAL DESK TILT WEDGE (WITH FRONT CATCH LIP) ====================
module desk_tilt_wedge() {
    if (tilt_angle > 0) {
        wedge_h = case_outer_l * tan(tilt_angle);
        lip_catch = 4.0;
        union() {
            difference() {
                linear_extrude(height = wedge_h + 4.0)
                    rounded_box_2d(case_outer_w, case_outer_l, corner_r);
                translate([0, -case_outer_l / 2, 4.0])
                    rotate([tilt_angle, 0, 0])
                        translate([0, case_outer_l / 2, wedge_h + 10.0])
                            cube([case_outer_w + 4, case_outer_l * 1.6, (wedge_h + 10.0) * 2], center = true);
            }
            // 4.0 mm tall front catch lip along -Y edge (overlaps 1.0 mm into wedge for clean manifold union)
            translate([0, -(case_outer_l / 2 + 1.0), (4.0 + lip_catch) / 2])
                cube([case_outer_w - corner_r * 2, 4.0, 4.0 + lip_catch], center = true);
        }
    }
}

// ==================== RENDER DISPATCH ====================
if (part == "diffuser") {
    diffuser_cap();
} else if (part == "case_top") {
    case_top_shell();
} else if (part == "case_base") {
    case_base_tray();
    if (tilt_angle > 0) {
        translate([case_outer_w + 8, 0, 0]) desk_tilt_wedge();
    }
} else if (part == "assembly") {
    // Upright assembled preview (case_top & diffuser flip around X -> Y_asm = -y)
    shell_h = case_inner_h + case_wall;
    color("SlateGray", 0.85) case_base_tray();
    color("WhiteSmoke", 0.72)
        translate([0, 0, shell_h + base_t])
            rotate([180, 0, 0])
                case_top_shell();
    color("Ivory", 0.95)
        translate([0, -ring_y_off, shell_h + base_t + halo_reveal])
            rotate([180, 0, 0])
                diffuser_cap();
}
