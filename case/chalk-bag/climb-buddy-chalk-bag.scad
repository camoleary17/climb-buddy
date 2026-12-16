// Climb Buddy — chalk-bag case for M5Stack Core2
// Squat chalk-bag pouch (prAna-style): wide mouth, soft belly,
 // large front panel with an obvious screen window on the face.
//
 // Units: mm
 // +X right, +Y up, +Z toward screen / front panel
 // Origin = Core2 center

/* [Part] */
part = "assembled"; // [assembled, assembled_with_skin, assembled_side, front, back, usb_door, skin, print_plate, bag_only]

/* [Core2] */
core_w = 54.0;
core_h = 54.0;
core_d = 16.5;

/* [Fit] */
clearance = 0.55;
wall = 3.0;

/* [Chalk bag — squat pouch, wide mouth] */
bag_h = 105;
belly_r = 58;         // ~116 mm wide
bottom_r = 50;
rim_outer_r = 52;     // mouth almost as wide as the belly
rim_inner_r = 44;
rim_h = 8;
flat = 6;

/* [Screen window on the front panel] */
screen_w = 48.0;      // large, unmistakable opening
screen_h = 38.0;
screen_r = 6.0;
screen_y = 3;
lip_h = 2.0;
lip_t = 3.5;
panel_flat_r = 40;    // round flat on the front face for the window

/* [Ports] */
usb_w = 10.5;
usb_h = 4.2;
usb_y = -2;
power_d = 5.8;
power_y = 4;
rst_w = 9.0;
rst_h = 4.8;

/* [Details] */
mesh_y = 22;
logo_y = -30;
logo_scale = 1.5;
loop_id = 8.5;
loop_od = 14.0;
loop_t = 5.5;

$fn = 64;

cavity_w = core_w + 2 * clearance;
cavity_h = core_h + 2 * clearance;
cavity_d = core_d + 2 * clearance;

board_front_z = cavity_d / 2;
case_front_z = board_front_z + wall;
seam_z = -cavity_d / 2 - 2.0;

module rounded_slot(w, h, r) {
  offset(r = r)
    square([max(0.01, w - 2 * r), max(0.01, h - 2 * r)], center = true);
}

module rr(w, h, t, r) {
  linear_extrude(height = t, center = true)
    rounded_slot(w, h, r);
}

// ---- Z-up bag (rim at +Z) ----------------------------------------------
module bag_profile_2d() {
  // Fat sack. Almost cylindrical through the middle; mouth stays wide.
  polygon([
    [0.01, 0],
    [bottom_r * 0.7, 0],
    [bottom_r, bag_h * 0.14],
    [belly_r, bag_h * 0.40],
    [belly_r, bag_h * 0.68],
    [rim_outer_r, bag_h * 0.88],
    [rim_outer_r, bag_h],
    [0.01, bag_h]
  ]);
}

module bag_body_zup() {
  difference() {
    union() {
      rotate_extrude(convexity = 8)
        bag_profile_2d();
      translate([0, 0, bag_h * 0.48])
        scale([1.03, 1.03, 0.70])
          sphere(r = belly_r * 0.88);
    }
    translate([0, 0, -20 + flat])
      cube([belly_r * 4, belly_r * 4, 40], center = true);
  }
}

module rim_zup() {
  translate([0, 0, bag_h - rim_h / 2])
    difference() {
      union() {
        cylinder(h = rim_h, r = rim_outer_r, center = true);
        rotate_extrude()
          translate([rim_outer_r - 1.0, 0]) circle(r = 2.2);
      }
      cylinder(h = rim_h + 2, r = rim_inner_r, center = true);
    }
}

module cinch_liner_zup() {
  translate([0, 0, bag_h - rim_h - 5])
    difference() {
      cylinder(h = 12, r1 = rim_inner_r + 1, r2 = rim_inner_r - 0.5, center = true);
      cylinder(h = 14, r1 = rim_inner_r - wall + 0.8, r2 = rim_inner_r - 2.5, center = true);
    }
}

module belt_loops_zup() {
  for (a = [150, 210])
    rotate([0, 0, a])
      translate([rim_outer_r - 0.5, 0, bag_h - rim_h / 2])
        rotate([90, 0, 0])
          difference() {
            hull() {
              translate([0, 2.5, 0]) cylinder(h = loop_t, d = loop_od, center = true);
              translate([-3, -3, 0]) cube([5, 3.5, loop_t], center = true);
            }
            cylinder(h = loop_t + 2, d = loop_id, center = true);
          }
}

module chalk_bag_zup() {
  union() {
    bag_body_zup();
    rim_zup();
    cinch_liner_zup();
    belt_loops_zup();
  }
}

// Pull the bag's front (+Y in Z-up) onto the Core2 screen plane (+Z).
module orient() {
  // After [-90]: front +Y -> -Z. After [0,180,0]: front -> +Z at roughly +belly_r.
  // Translate Z so that front lands at case_front_z.
  translate([0, -bag_h * 0.50, -belly_r + case_front_z])
    rotate([0, 180, 0])
      rotate([-90, 0, 0])
        children();
}

module chalk_bag_solid() {
  difference() {
    orient() chalk_bag_zup();
    // Round flat on the front face for the screen window (logo-panel area).
    translate([0, screen_y, case_front_z + 40])
      cylinder(h = 80, r = panel_flat_r, center = true);
  }
}

module core_pocket() {
  cube([cavity_w, cavity_h, cavity_d + 1.0], center = true);
}

module bag_interior_void() {
  difference() {
    orient()
      translate([0, 0, bag_h * 0.48])
        scale([0.76, 0.76, 0.68])
          sphere(r = belly_r);
    cube([cavity_w + 2 * wall + 8, cavity_h + 2 * wall + 10, cavity_d + 2 * wall + 14], center = true);
  }
}

module mouth_bore() {
  orient()
    translate([0, 0, bag_h - rim_h / 2])
      cylinder(h = rim_h + 18, r = rim_inner_r - 0.4, center = true);
}

module screen_opening() {
  // Hard through-cut along Z so the window cannot remain a blind pocket.
  translate([0, screen_y, 0])
    linear_extrude(height = 100, center = true)
      rounded_slot(screen_w, screen_h, screen_r);
}

module screen_lip() {
  // Raised frame only; center is empty and stays empty after screen_opening.
  translate([0, screen_y, case_front_z - 0.4])
    linear_extrude(height = lip_h + 0.8)
      difference() {
        rounded_slot(screen_w + 2 * lip_t, screen_h + 2 * lip_t, screen_r + 1.2);
        rounded_slot(screen_w + 0.6, screen_h + 0.6, screen_r);
      }
}

module usb_opening() {
  translate([cavity_w / 2 + 16, usb_y, 0])
    cube([40, usb_w + 3.2, usb_h + 3.2], center = true);
  translate([cavity_w / 2 + wall + 4.5, usb_y, 0])
    cube([6.5, usb_w + 10, usb_h + 10], center = true);
}

module power_opening() {
  translate([-cavity_w / 2 - 14, power_y, 0])
    rotate([0, 90, 0])
      cylinder(h = 36, d = power_d, center = true);
}

module rst_opening() {
  translate([0, -cavity_h / 2 - 14, 0])
    cube([rst_w, 36, rst_h], center = true);
}

module speaker_mesh() {
  translate([0, mesh_y, case_front_z])
    for (r = [0:2], c = [0:5])
      translate([(c - 2.5) * 2.8, (r - 1) * 2.8, 0])
        cylinder(h = 24, d = 1.35, center = true);
}

module logo_2d() {
  scale([logo_scale, logo_scale]) {
    translate([-5, -7]) square([10, 7]);
    translate([-4, 0]) square([8, 1.2]);
    translate([-3.2, 1.2]) square([6.4, 1]);
    translate([-2.5, 2.2]) square([5, 4.2]);
    translate([-1.6, 4.4]) square([1.1, 1.1]);
    translate([0.5, 4.4]) square([1.1, 1.1]);
    translate([-1.2, 2.7]) square([2.4, 0.7]);
  }
}

module logo_recess() {
  translate([0, logo_y, case_front_z])
    linear_extrude(0.85)
      logo_2d();
}

module tongue() {
  translate([0, 0, seam_z])
    difference() {
      rr(cavity_w + 2 * wall + 4, cavity_h + 2 * wall + 6, 3.4, 5);
      cube([cavity_w - 0.2, cavity_h - 0.2, 6], center = true);
    }
}

module groove() {
  translate([0, 0, seam_z])
    difference() {
      rr(cavity_w + 2 * wall + 7.5, cavity_h + 2 * wall + 9.5, 3.8, 6);
      rr(cavity_w + 2 * wall + 4.5, cavity_h + 2 * wall + 6.5, 4.4, 5);
      cube([cavity_w - 0.2, cavity_h - 0.2, 7], center = true);
    }
}

module front_keep() {
  translate([0, 0, 200 + seam_z]) cube([500, 500, 400], center = true);
}

module back_keep() {
  translate([0, 0, -200 + seam_z]) cube([500, 500, 400], center = true);
}

module cutouts_common() {
  core_pocket();
  usb_opening();
  power_opening();
  rst_opening();
}

module window_sleeve() {
  // Dark well around the tunnel so the opening reads as a hole, not a filled panel.
  translate([0, screen_y, case_front_z - 4])
    difference() {
      linear_extrude(height = 8, center = true)
        rounded_slot(screen_w + 3, screen_h + 3, screen_r + 1);
      linear_extrude(height = 10, center = true)
        rounded_slot(screen_w, screen_h, screen_r);
    }
}

module front_shell() {
  difference() {
    union() {
      intersection() {
        chalk_bag_solid();
        front_keep();
      }
      tongue();
      color("#2a2a2a") window_sleeve();
    }
    cutouts_common();
    bag_interior_void();
    speaker_mesh();
    logo_recess();
    mouth_bore();
    screen_opening();
  }
  difference() {
    screen_lip();
    screen_opening();
  }
}

module back_shell() {
  difference() {
    union() {
      intersection() {
        chalk_bag_solid();
        back_keep();
      }
      hull() {
        translate([0, 0, seam_z - 1])
          intersection() {
            chalk_bag_solid();
            cube([cavity_w + 22, cavity_h + 24, 4], center = true);
          }
        groove();
      }
    }
    cutouts_common();
    bag_interior_void();
    mouth_bore();
    translate([0, -cavity_h / 2 - 16, seam_z - 10])
      cube([28, 18, 18], center = true);
  }
}

module usb_door() {
  dw = usb_w + 7;
  dh = usb_h + 7;
  difference() {
    union() {
      rr(dh, dw, 1.8, 1.2);
      for (y = [-dw / 2 + 1.5, dw / 2 - 1.5])
        translate([-dh / 2 + 0.2, y, 0])
          rotate([0, 90, 0]) cylinder(h = 3.2, d = 3.2, center = true);
      translate([dh / 2 - 0.2, 0, 0]) sphere(r = 1.1);
    }
    for (y = [-dw / 2 + 1.5, dw / 2 - 1.5])
      translate([-dh / 2 + 0.2, y, 0])
        rotate([0, 90, 0]) cylinder(h = 5, d = 1.9, center = true);
  }
}

module colorway_skin() {
  ow = screen_w + 14;
  oh = screen_h + 16;
  translate([0, screen_y, case_front_z + lip_h + 0.7])
    difference() {
      union() {
        rr(ow, oh, 1.5, 9);
        for (x = [-ow / 2 + 3.2, ow / 2 - 3.2])
          translate([x, -1, -1.3]) cube([1.6, 7, 2.8], center = true);
      }
      linear_extrude(height = 4, center = true)
        rounded_slot(screen_w + 0.6, screen_h + 0.6, screen_r);
    }
}

module preview_screen() {
  // Neon panel seated just behind the window opening — must be visible through the hole.
  color("#041018")
    translate([0, screen_y, case_front_z - 3.5])
      cube([screen_w - 1, screen_h - 1, 1.2], center = true);
  color("#00f0ff")
    translate([0, screen_y, case_front_z - 2.7])
      linear_extrude(height = 1.0)
        rounded_slot(screen_w - 4, screen_h - 6, max(1, screen_r - 2));
}

module assembled() {
  // No colorway skin here — it looked like a solid plate over the window.
  color("#cbb79a") front_shell();
  color("#b9a68c") back_shell();
  color("#8f8578")
    translate([cavity_w / 2 + wall + 4, usb_y, 0])
      rotate([0, 0, 90]) usb_door();
  preview_screen();
}

module assembled_with_skin() {
  assembled();
  color("#ecd6da") colorway_skin();
}

module assembled_side() {
  rotate([0, -90, 0]) assembled();
}

module print_plate() {
  translate([-80, 0, -case_front_z - 2]) front_shell();
  translate([80, 0, 45]) rotate([0, 180, 0]) back_shell();
  translate([0, -105, 0.9]) usb_door();
  translate([0, 110, 0]) rotate([0, 180, 0]) colorway_skin();
}

if (part == "assembled") assembled();
else if (part == "assembled_with_skin") assembled_with_skin();
else if (part == "assembled_side") assembled_side();
else if (part == "front") front_shell();
else if (part == "back") back_shell();
else if (part == "usb_door") usb_door();
else if (part == "skin") colorway_skin();
else if (part == "print_plate") print_plate();
else if (part == "bag_only") chalk_bag_solid();
