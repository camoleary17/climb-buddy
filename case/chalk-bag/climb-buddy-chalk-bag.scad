// Climb Buddy — chalk-bag case for M5Stack Core2
// Silhouette modeled after a classic round chalk bag (prAna Originals style):
 // soft pouch belly, circular top rim, cinch throat, front panel window.
// The Core2 is buried inside — outer shape must read as a chalk bag first.
//
 // Units: mm
 // Design space after orient():
 //   +X = right, +Y = up, +Z = toward the front panel / screen
 // Origin ≈ center of the Core2

/* [Part] */
part = "assembled"; // [assembled, assembled_side, front, back, usb_door, skin, print_plate, bag_only]

/* [Core2] */
core_w = 54.0;
core_h = 54.0;
core_d = 16.5;

/* [Fit] */
clearance = 0.55;
wall = 3.0;

/* [Chalk bag body — pouch proportions] */
bag_h = 145;          // bottom to rim top
belly_r = 58;         // widest radius (≈116 mm across)
bottom_r = 48;
shoulder_r = 46;
neck_r = 34;
rim_outer_r = 38;
rim_inner_r = 28;
rim_h = 10;
cinch_drop = 18;      // how far the throat gathers below the rim
flat = 8;             // slight desk flat on the bottom

/* [Front panel + screen window] */
panel_bulge = 4.5;
screen_w = 40.0;
screen_h = 30.5;
screen_r = 11.0;
screen_y = 6;         // relative to Core2 center / bag mid
lip_h = 1.4;
lip_t = 2.8;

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
logo_y = -36;
logo_scale = 1.7;
loop_id = 8.5;
loop_od = 14.5;
loop_t = 5.5;

$fn = 64;

cavity_w = core_w + 2 * clearance;
cavity_h = core_h + 2 * clearance;
cavity_d = core_d + 2 * clearance;

// Core2 sits in the front of the pouch, screen facing +Z.
board_front_z = cavity_d / 2;
case_front_z = board_front_z + wall;
seam_z = -cavity_d / 2 - 2.0;

// Bag is built with Z-up for rotate_extrude, then tipped to Y-up.
bag_z_up_shift = 0;

module rounded_slot(w, h, r) {
  offset(r = r)
    square([max(0.01, w - 2 * r), max(0.01, h - 2 * r)], center = true);
}

module rr(w, h, t, r) {
  linear_extrude(height = t, center = true)
    rounded_slot(w, h, r);
}

// ---- Z-up chalk bag solid (rim at +Z) ---------------------------------
module bag_profile_solid_2d() {
  // Outer silhouette of a soft chalk bag, then hollowed by difference later.
  polygon([
    [0.01, 0],
    [bottom_r * 0.55, 0],
    [bottom_r, bag_h * 0.10],
    [belly_r, bag_h * 0.38],
    [belly_r * 0.98, bag_h * 0.52],
    [shoulder_r, bag_h * 0.72],
    [neck_r, bag_h * 0.86],
    [rim_outer_r, bag_h * 0.90],
    [rim_outer_r, bag_h],
    [0.01, bag_h]
  ]);
}

module bag_body_zup() {
  difference() {
    union() {
      // Soft pouch via revolution
      rotate_extrude(convexity = 10)
        bag_profile_solid_2d();
      // Slightly pudgier belly (cute overstuffed look)
      translate([0, 0, bag_h * 0.40])
        scale([1.05, 1.05, 0.78])
          sphere(r = belly_r * 0.92);
    }
    // Desk flat
    translate([0, 0, -20 + flat])
      cube([belly_r * 4, belly_r * 4, 40], center = true);
  }
}

module rim_zup() {
  translate([0, 0, bag_h - rim_h / 2])
    difference() {
      cylinder(h = rim_h, r = rim_outer_r, center = true);
      cylinder(h = rim_h + 1, r = rim_inner_r, center = true);
    }
  // Soft outer bead on the rim
  translate([0, 0, bag_h - rim_h / 2])
    rotate_extrude()
      translate([rim_outer_r - 1.2, 0])
        circle(r = 2.2);
}

module cinch_throat_zup() {
  // Gathered fabric throat under the rim (visual only / hollow).
  translate([0, 0, bag_h - rim_h - cinch_drop / 2])
    difference() {
      cylinder(h = cinch_drop + 2, r1 = neck_r + 2, r2 = rim_inner_r + 1, center = true);
      cylinder(h = cinch_drop + 4, r1 = neck_r - wall, r2 = rim_inner_r - 1.5, center = true);
    }
}

module belt_loops_zup() {
  // Two webbing loops at the back of the rim, like the reference.
  for (a = [155, 205])
    rotate([0, 0, a])
      translate([rim_outer_r - 1, 0, bag_h - rim_h / 2])
        rotate([90, 0, 0])
          difference() {
            hull() {
              translate([0, 3, 0]) cylinder(h = loop_t, d = loop_od, center = true);
              translate([-4, -4, 0]) cube([6, 4, loop_t], center = true);
            }
            cylinder(h = loop_t + 2, d = loop_id, center = true);
          }
}

module front_panel_bulge_zup() {
  // Shield / oval front panel like the pink face of the prAna bag.
  translate([0, belly_r * 0.55, bag_h * 0.42])
    rotate([72, 0, 0])
      scale([0.92, 1.05, 0.35])
        sphere(r = belly_r * 0.78);
}

module chalk_bag_zup() {
  union() {
    bag_body_zup();
    rim_zup();
    cinch_throat_zup();
    belt_loops_zup();
    front_panel_bulge_zup();
  }
}

// Tip Z-up bag into Y-up, screen-forward (+Z) world, and park Core2 inside.
module orient() {
  // [-90,0,0]: rim (+Z) -> +Y. Front panel (+Y) -> -Z.
  // [0,180,0]: flip so the front panel faces +Z (screen side).
  translate([0, -bag_h * 0.42, -belly_r * 0.20])
    rotate([0, 180, 0])
      rotate([-90, 0, 0])
        children();
}

module chalk_bag_solid() {
  orient() chalk_bag_zup();
}

module core_pocket() {
  cube([cavity_w, cavity_h, cavity_d + 1.0], center = true);
}

module bag_interior_void() {
  // Hollow the pouch; leave thick walls. Keep a solid pocket around the Core2.
  difference() {
    orient()
      translate([0, 0, bag_h * 0.42])
        scale([0.78, 0.78, 0.72])
          sphere(r = belly_r);
    // Protect a block around the board so snaps / cavity walls remain.
    cube([cavity_w + 2 * wall + 6, cavity_h + 2 * wall + 8, cavity_d + 2 * wall + 10], center = true);
  }
}

module screen_opening() {
  translate([0, screen_y, case_front_z])
    linear_extrude(height = 30, center = true)
      rounded_slot(screen_w, screen_h, screen_r);
}

module screen_lip() {
  // Raised soft rim; deep overlap into the front wall keeps it fused.
  translate([0, screen_y, case_front_z - 2.0])
    linear_extrude(height = lip_h + 3.5)
      difference() {
        rounded_slot(screen_w + 2 * lip_t, screen_h + 2 * lip_t, screen_r + 1.5);
        rounded_slot(screen_w - 0.2, screen_h - 0.2, screen_r);
      }
}

module usb_opening() {
  translate([cavity_w / 2 + 18, usb_y, 0])
    cube([44, usb_w + 3.2, usb_h + 3.2], center = true);
  translate([cavity_w / 2 + wall + 5, usb_y, 0])
    cube([7, usb_w + 10, usb_h + 10], center = true);
}

module power_opening() {
  translate([-cavity_w / 2 - 16, power_y, 0])
    rotate([0, 90, 0])
      cylinder(h = 40, d = power_d, center = true);
}

module rst_opening() {
  translate([0, -cavity_h / 2 - 16, 0])
    cube([rst_w, 40, rst_h], center = true);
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
    linear_extrude(0.9)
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
  translate([0, 0, 200 + seam_z])
    cube([500, 500, 400], center = true);
}

module back_keep() {
  translate([0, 0, -200 + seam_z])
    cube([500, 500, 400], center = true);
}

module cutouts_common() {
  core_pocket();
  usb_opening();
  power_opening();
  rst_opening();
}

module front_shell() {
  difference() {
    union() {
      intersection() {
        chalk_bag_solid();
        front_keep();
      }
      tongue();
      screen_lip();
    }
    cutouts_common();
    bag_interior_void();
    screen_opening();
    speaker_mesh();
    logo_recess();
    // Open the decorative cinch / rim bore so it reads as a real bag mouth
    orient()
      translate([0, 0, bag_h - rim_h / 2])
        cylinder(h = rim_h + cinch_drop + 8, r = rim_inner_r - 0.5, center = true);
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
    orient()
      translate([0, 0, bag_h - rim_h / 2])
        cylinder(h = rim_h + cinch_drop + 8, r = rim_inner_r - 0.5, center = true);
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
  ow = screen_w + 16;
  oh = screen_h + 18;
  translate([0, screen_y, case_front_z + lip_h + 0.8])
    difference() {
      union() {
        rr(ow, oh, 1.5, 12);
        for (x = [-ow / 2 + 3.5, ow / 2 - 3.5])
          translate([x, -1, -1.3]) cube([1.6, 7, 2.8], center = true);
      }
      linear_extrude(height = 4, center = true)
        rounded_slot(screen_w + 0.6, screen_h + 0.6, screen_r);
    }
}

module assembled() {
  color("#d6c1b0") front_shell();       // tan side vibe
  color("#c4b09f") back_shell();
  color("#8f8578")
    translate([cavity_w / 2 + wall + 4, usb_y, 0])
      rotate([0, 0, 90]) usb_door();
  color("#e7d5d8") colorway_skin();     // soft pink panel vibe
}

module assembled_side() {
  rotate([0, -90, 0]) assembled();
}

module print_plate() {
  translate([-85, 0, -case_front_z - 2]) front_shell();
  translate([85, 0, 55]) rotate([0, 180, 0]) back_shell();
  translate([0, -120, 0.9]) usb_door();
  translate([0, 125, 0]) rotate([0, 180, 0]) colorway_skin();
}

if (part == "assembled") assembled();
else if (part == "assembled_side") assembled_side();
else if (part == "front") front_shell();
else if (part == "back") back_shell();
else if (part == "usb_door") usb_door();
else if (part == "skin") colorway_skin();
else if (part == "print_plate") print_plate();
else if (part == "bag_only") chalk_bag_solid();
