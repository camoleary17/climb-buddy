// Climb Buddy — chalk-bag case for M5Stack Core2
// Gift-ready snap-fit shell: chalk-bag silhouette, raised screen lip,
// USB hinge door, power/RST access, speaker mesh, pixel-buddy logo,
 // carabiner loop, flat bottom, optional colorway skin.
//
// Units: mm
// +X = right (USB), +Y = up, +Z = toward screen
// Origin = Core2 center

/* [Part] */
part = "assembled"; // [assembled, front, back, usb_door, skin, print_plate]

/* [Core2] */
core_w = 54.0;
core_h = 54.0;
core_d = 16.5;

/* [Fit] */
clearance = 0.55;
wall = 2.8;

/* [Bag silhouette] */
bag_w = 84;     // left-right
bag_h = 100;    // bottom-top
bag_d = 52;     // back-front depth of the soft body
flat = 7;       // flatten bottom for desks

/* [Screen window] */
screen_w = 46.0;
screen_h = 36.5;
screen_y = 4.0;
lip_h = 1.8;
lip_t = 2.4;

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
logo_y = -32;
logo_scale = 1.55;
loop_id = 8.5;
loop_od = 15;
loop_t = 6.5;

$fn = 40;

cavity_w = core_w + 2 * clearance;
cavity_h = core_h + 2 * clearance;
cavity_d = core_d + 2 * clearance;

board_front_z = cavity_d / 2;
case_front_z = board_front_z + wall;
seam_z = -cavity_d / 2 - 1.2;

module rr(w, h, t, r) {
  linear_extrude(height = t, center = true)
    offset(r = r)
      square([max(0.01, w - 2 * r), max(0.01, h - 2 * r)], center = true);
}

module chalk_bag_solid() {
  // Soft vertical chalk bag. Front is sliced flat for the screen face.
  difference() {
    hull() {
      // belly
      translate([0, -4, -8])
        resize([bag_w, bag_h * 0.72, bag_d])
          sphere(r = 22);
      // shoulders / cinch
      translate([0, 28, -10])
        resize([bag_w * 0.72, 28, bag_d * 0.72])
          sphere(r = 14);
      translate([0, 42, -10])
        resize([bag_w * 0.5, 16, bag_d * 0.5])
          sphere(r = 10);
      // lower round
      translate([0, -22, -9])
        resize([bag_w * 0.9, 36, bag_d * 0.88])
          sphere(r = 16);
    }
    // flat bottom
    translate([0, -bag_h / 2 - 15 + flat, -8])
      cube([bag_w * 2, 40, bag_d * 2], center = true);
    // flat front face at the screen plane
    translate([0, 0, case_front_z + 50])
      cube([bag_w * 2, bag_h * 2, 100], center = true);
  }
}

module wall_shell() {
  // Hollow the bag, leave thick walls; keep a Core2 pocket up front.
  difference() {
    chalk_bag_solid();
    // interior void behind / around the board
    translate([0, 2, -6])
      resize([bag_w - 2 * wall - 4, bag_h - 2 * wall - 18, bag_d - 2 * wall - 6])
        sphere(r = 18);
  }
}

module core_pocket() {
  // Board cavity only. Front wall is opened by screen_opening so the
  // raised lip can stay fused to the face around the window.
  cube([cavity_w, cavity_h, cavity_d + 0.6], center = true);
}

module screen_opening() {
  translate([0, screen_y, case_front_z])
    cube([screen_w, screen_h, wall * 4], center = true);
}

module screen_lip() {
  translate([0, screen_y, case_front_z + lip_h / 2 - 0.05])
    difference() {
      rr(screen_w + 2 * lip_t, screen_h + 2 * lip_t, lip_h, 1.5);
      cube([screen_w, screen_h, lip_h + 1], center = true);
    }
}

module usb_opening() {
  translate([cavity_w / 2 + 10, usb_y, 0])
    cube([24, usb_w + 3.2, usb_h + 3.2], center = true);
  translate([cavity_w / 2 + wall + 2.5, usb_y, 0])
    cube([5, usb_w + 9, usb_h + 9], center = true);
}

module power_opening() {
  translate([-cavity_w / 2 - 8, power_y, 0])
    rotate([0, 90, 0])
      cylinder(h = 20, d = power_d, center = true);
}

module rst_opening() {
  translate([0, -cavity_h / 2 - 8, 0])
    cube([rst_w, 20, rst_h], center = true);
}

module speaker_mesh() {
  translate([0, mesh_y, case_front_z])
    for (r = [0:2], c = [0:5])
      translate([(c - 2.5) * 2.8, (r - 1) * 2.8, 0])
        cylinder(h = wall * 4, d = 1.35, center = true);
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
      rr(cavity_w + 2 * wall + 2, cavity_h + 2 * wall + 4, 3.2, 3);
      cube([cavity_w - 0.6, cavity_h - 0.6, 5], center = true);
    }
}

module groove() {
  translate([0, 0, seam_z])
    difference() {
      rr(cavity_w + 2 * wall + 5.5, cavity_h + 2 * wall + 7.5, 3.6, 3.5);
      rr(cavity_w + 2 * wall + 2.5, cavity_h + 2 * wall + 4.5, 4.0, 3);
      cube([cavity_w - 0.6, cavity_h - 0.6, 6], center = true);
    }
}

module carabiner_loop() {
  // Mount high on the back half; neck digs into the bag belly.
  lz = seam_z - 9;
  ly = 18;
  difference() {
    hull() {
      translate([0, ly - 6, lz])
        cube([loop_t + 2, 18, 16], center = true);
      translate([0, ly + 10, lz])
        rotate([0, 90, 0])
          cylinder(h = loop_t, d = loop_od, center = true);
    }
    translate([0, ly + 10, lz])
      rotate([0, 90, 0])
        cylinder(h = loop_t + 4, d = loop_id, center = true);
  }
}

module front_keep() {
  translate([0, 0, 120 + seam_z])
    cube([300, 300, 240], center = true);
}

module back_keep() {
  translate([0, 0, -120 + seam_z])
    cube([300, 300, 240], center = true);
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
      // Local thickening around the Core2 so the lip bonds to real material.
      hull() {
        translate([0, 0, case_front_z - wall / 2])
          rr(cavity_w + 2 * wall + 2, cavity_h + 2 * wall + 4, wall, 4);
        translate([0, 0, seam_z + 0.8])
          rr(cavity_w + 2 * wall, cavity_h + 2 * wall + 2, 0.8, 3);
      }
      tongue();
      // Lip ring overlaps the front face outside the screen cut so it stays fused.
      translate([0, screen_y, case_front_z + lip_h / 2 - 0.6])
        difference() {
          rr(screen_w + 2 * lip_t, screen_h + 2 * lip_t, lip_h + 1.2, 1.5);
          cube([screen_w, screen_h, lip_h + 2], center = true);
        }
    }
    cutouts_common();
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
      hull() {
        intersection() {
          chalk_bag_solid();
          translate([0, 0, seam_z - 0.5])
            cube([cavity_w + 12, cavity_h + 14, 3], center = true);
        }
        groove();
      }
      carabiner_loop();
    }
    cutouts_common();
    // open the hollow interior on the back half
    translate([0, 2, seam_z - 14])
      resize([bag_w - 2 * wall - 6, bag_h - 30, 30])
        sphere(r = 16);
    translate([0, -cavity_h / 2 - 12, seam_z - 7])
      cube([24, 14, 14], center = true);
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
  ow = screen_w + 12;
  oh = screen_h + 16;
  translate([0, screen_y, case_front_z + lip_h + 0.75])
    difference() {
      union() {
        rr(ow, oh, 1.5, 3);
        for (x = [-ow / 2 + 2.4, ow / 2 - 2.4])
          translate([x, -1, -1.3]) cube([1.6, 7, 2.8], center = true);
      }
      cube([screen_w + 0.6, screen_h + 0.6, 4], center = true);
    }
}

module assembled() {
  color("#c9d5c4") front_shell();
  color("#a7b6a1") back_shell();
  color("#879483")
    translate([cavity_w / 2 + wall + 2, usb_y, 0])
      rotate([0, 0, 90]) usb_door();
  color("#dbe4d5") colorway_skin();
}

module print_plate() {
  translate([-60, 0, -case_front_z - lip_h]) front_shell();
  translate([60, 0, 30]) rotate([0, 180, 0]) back_shell();
  translate([0, -80, 0.9]) usb_door();
  translate([0, 85, 0]) rotate([0, 180, 0]) colorway_skin();
}

if (part == "assembled") assembled();
else if (part == "front") front_shell();
else if (part == "back") back_shell();
else if (part == "usb_door") usb_door();
else if (part == "skin") colorway_skin();
else if (part == "print_plate") print_plate();
