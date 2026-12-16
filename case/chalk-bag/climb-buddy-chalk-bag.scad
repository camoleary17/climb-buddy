// Climb Buddy — chalk-bag case for M5Stack Core2
// Tall soft chalk bag that fully hides the Core2 box. The board is
 // buried inside; only a small rounded screen window shows on the
// curved front face.
//
 // Units: mm
// +X = right (USB), +Y = up, +Z = toward screen / front of bag
// Origin = Core2 center

/* [Part] */
part = "assembled"; // [assembled, assembled_side, front, back, usb_door, skin, print_plate]

/* [Core2] */
core_w = 54.0;
core_h = 54.0;
core_d = 16.5;

/* [Fit] */
clearance = 0.55;
wall = 3.2;

/* [Bag — much larger than the board so no Core2 outline shows] */
bag_w = 128;   // width
bag_h = 168;   // height — upright chalk-bag proportion
bag_d = 102;   // depth — most of the bulk sits behind the board
flat = 11;

/* [Screen window — small rounded portal in a curved face] */
screen_w = 42.0;
screen_h = 32.5;
screen_y = 10.0;
screen_r = 12.0;   // soft squircle — not a phone bezel
lip_h = 1.5;
lip_t = 3.2;

/* [Ports] */
usb_w = 10.5;
usb_h = 4.2;
usb_y = -2;
power_d = 5.8;
power_y = 4;
rst_w = 9.0;
rst_h = 4.8;

/* [Details] */
mesh_y = 26;
logo_y = -48;
logo_scale = 2.0;
loop_id = 9.0;
loop_od = 16.5;
loop_t = 7.5;

$fn = 52;

cavity_w = core_w + 2 * clearance;
cavity_h = core_h + 2 * clearance;
cavity_d = core_d + 2 * clearance;

board_front_z = cavity_d / 2;
case_front_z = board_front_z + wall;
seam_z = -cavity_d / 2 - 2.5;

// Bag mass sits behind the board.
bag_z = -22;

module rounded_slot(w, h, r) {
  offset(r = r)
    square([max(0.01, w - 2 * r), max(0.01, h - 2 * r)], center = true);
}

module rr(w, h, t, r) {
  linear_extrude(height = t, center = true)
    rounded_slot(w, h, r);
}

module chalk_bag_solid() {
  // Upright chalk bag: round belly, cinch top, flat bottom.
  // Front stays curved — only a tiny local bite for the screen window.
  difference() {
    union() {
      // main belly
      hull() {
        translate([0, 0, bag_z])
          resize([bag_w, bag_h * 0.62, bag_d * 0.92])
            sphere(r = 34);
        translate([0, -30, bag_z - 2])
          resize([bag_w * 0.95, bag_h * 0.38, bag_d * 0.88])
            sphere(r = 26);
        translate([0, 34, bag_z - 2])
          resize([bag_w * 0.82, 40, bag_d * 0.80])
            sphere(r = 20);
      }
      // cinch crown
      hull() {
        translate([0, 52, bag_z - 3])
          resize([bag_w * 0.58, 26, bag_d * 0.55])
            sphere(r = 14);
        translate([0, 68, bag_z - 3])
          resize([bag_w * 0.36, 16, bag_d * 0.34])
            sphere(r = 10);
      }
    }
    // desk flat
    translate([0, -bag_h / 2 - 25 + flat, bag_z])
      cube([bag_w * 2, 60, bag_d * 2], center = true);
    // Round local face only — no rectangular patch that outlines the Core2.
    translate([0, screen_y, case_front_z + 20])
      cylinder(h = 50, d = max(screen_w, screen_h) + 14, center = true);
  }
}

module core_pocket() {
  cube([cavity_w, cavity_h, cavity_d + 1.0], center = true);
}

module bag_interior_void() {
  translate([0, 2, bag_z - 2])
    resize([bag_w - 2 * wall - 14, bag_h - 48, bag_d - 2 * wall - 18])
      sphere(r = 28);
}

module screen_opening() {
  translate([0, screen_y, case_front_z])
    linear_extrude(height = wall * 6, center = true)
      rounded_slot(screen_w, screen_h, screen_r);
}

module screen_lip() {
  // Grow a local raised rim out of the bag face itself so it stays fused.
  intersection() {
    translate([0, screen_y, case_front_z + 2])
      cube([screen_w + 2 * lip_t + 10, screen_h + 2 * lip_t + 10, 16], center = true);
    minkowski() {
      intersection() {
        chalk_bag_solid();
        translate([0, screen_y, case_front_z - 0.8])
          linear_extrude(height = 2.0)
            difference() {
              rounded_slot(screen_w + 2 * lip_t, screen_h + 2 * lip_t, screen_r + 1.4);
              rounded_slot(screen_w + 1, screen_h + 1, screen_r);
            }
      }
      sphere(r = lip_h);
    }
  }
}

module usb_opening() {
  translate([cavity_w / 2 + 16, usb_y, 0])
    cube([40, usb_w + 3.2, usb_h + 3.2], center = true);
  translate([cavity_w / 2 + wall + 5, usb_y, 0])
    cube([7, usb_w + 10, usb_h + 10], center = true);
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
      translate([(c - 2.5) * 2.9, (r - 1) * 2.9, 0])
        cylinder(h = wall * 6, d = 1.4, center = true);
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
  translate([0, logo_y, case_front_z - 0.4])
    linear_extrude(1.0)
      logo_2d();
}

module tongue() {
  translate([0, 0, seam_z])
    difference() {
      rr(cavity_w + 2 * wall + 4, cavity_h + 2 * wall + 6, 3.6, 5);
      cube([cavity_w - 0.2, cavity_h - 0.2, 6], center = true);
    }
}

module groove() {
  // Simple overlapping rim — avoid fragile corner scraps.
  translate([0, 0, seam_z])
    difference() {
      rr(cavity_w + 2 * wall + 8, cavity_h + 2 * wall + 10, 4.0, 6);
      rr(cavity_w + 2 * wall + 4.6, cavity_h + 2 * wall + 6.6, 4.6, 5);
      cube([cavity_w - 0.2, cavity_h - 0.2, 7], center = true);
    }
}

module carabiner_loop() {
  lz = seam_z - 12;
  ly = 44;
  difference() {
    hull() {
      translate([0, ly - 14, lz])
        cube([loop_t + 3, 28, 20], center = true);
      translate([0, ly + 14, lz])
        rotate([0, 90, 0])
          cylinder(h = loop_t, d = loop_od, center = true);
    }
    translate([0, ly + 14, lz])
      rotate([0, 90, 0])
        cylinder(h = loop_t + 4, d = loop_id, center = true);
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
  }
}

module back_shell() {
  difference() {
    union() {
      intersection() {
        chalk_bag_solid();
        back_keep();
      }
      // Fuse groove into bag without separate scraps.
      hull() {
        translate([0, 0, seam_z - 1])
          intersection() {
            chalk_bag_solid();
            cube([cavity_w + 20, cavity_h + 22, 4], center = true);
          }
        groove();
      }
      carabiner_loop();
    }
    cutouts_common();
    bag_interior_void();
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
  oh = screen_h + 20;
  translate([0, screen_y, case_front_z + lip_h + 0.7])
    difference() {
      union() {
        rr(ow, oh, 1.5, 11);
        for (x = [-ow / 2 + 3.5, ow / 2 - 3.5])
          translate([x, -1, -1.3]) cube([1.6, 7, 2.8], center = true);
      }
      linear_extrude(height = 4, center = true)
        rounded_slot(screen_w + 0.6, screen_h + 0.6, screen_r);
    }
}

module assembled() {
  color("#c9d5c4") front_shell();
  color("#a7b6a1") back_shell();
  color("#879483")
    translate([cavity_w / 2 + wall + 4, usb_y, 0])
      rotate([0, 0, 90]) usb_door();
  color("#dbe4d5") colorway_skin();
}

module assembled_side() {
  rotate([0, -90, 0]) assembled();
}

module print_plate() {
  translate([-80, 0, -case_front_z - lip_h]) front_shell();
  translate([80, 0, 50]) rotate([0, 180, 0]) back_shell();
  translate([0, -110, 0.9]) usb_door();
  translate([0, 115, 0]) rotate([0, 180, 0]) colorway_skin();
}

if (part == "assembled") assembled();
else if (part == "assembled_side") assembled_side();
else if (part == "front") front_shell();
else if (part == "back") back_shell();
else if (part == "usb_door") usb_door();
else if (part == "skin") colorway_skin();
else if (part == "print_plate") print_plate();
