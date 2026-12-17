// Climb-buddy case. First printable prototype.
//
// The Core2 drops in through the top of the body, screen toward the window,
// and the pleated lid snaps on. Body: the round chalk-bag shell, with a flat
// bezel for the full screen, speaker holes on the right, and two loops at
// the back. Lid: the closed pleated collar.
//
// Frame: origin at the Core2's center. +X speaker side, +Y out of the screen,
// +Z up toward the lid, which is the status-bar end of the board.
//
// Assumed print: 0.4 mm nozzle, 0.20 mm layers, PETG. Print the body mouth-up
// on the flat bottom, and the lid skirt-down. The loops are cord loops, not
// climbing hardware. Outer ball is 100 mm across. Loop opening is 14 mm.
//
//   openscad -D 'part="body"' --export-format binstl -o case/stl/body.stl case/climb-buddy-case.scad
//   openscad -D 'part="lid"'  --export-format binstl -o case/stl/lid.stl  case/climb-buddy-case.scad

part = "preview"; // preview | body | lid | section | fit_clash | fit_float | fit_window

/* [Board] */
board_w = 54;
board_h = 54;
board_d = 16.5;
gap = 0.45;

// Lit area is 40.80 x 30.60 and sits on the board center within 0.3 mm.
// The hole is larger so a 0.4 mm nozzle does not cover pixels.
window_w = 43.4;
window_h = 32.6;

usb_z = 0.05;
usb_y = -8.22;
power_z = -13.07;
power_y = -8.75;
reset_x = 13.95;
reset_y = -8.75;

/* [Body] */
face_y = 2.8;
ball_r = 50;
ball_y = -8;
ball_z = -3;
neck_y = -8;
neck_r = 34.5;
rim_z = 52;
neck_z0 = 30;
wall = 2.6;
flat_z = -48;

bead_z = 42;
bead_rise = 0.8;
bead_half = 1.05;

/* [Lid] */
lid_gap = 0.35;
skirt_t = 2.4;
skirt_h = 18;
rib_n = 18;

/* [Loops] */
loop_in_w = 14;
loop_stock = 4.2;
loop_spread = 32;

fn = 80;

module board_solid() {
  translate([-board_w / 2, -board_d, -board_h / 2])
    cube([board_w, board_d, board_h]);
}

module active_area() {
  // Datasheet lit area, thickened through the bezel.
  translate([-20.43, -0.4, -15.32])
    cube([40.86, face_y + 2, 30.64]);
}

module ball() {
  translate([0, ball_y, ball_z])
    sphere(r = ball_r, $fn = fn);
}

module outer_shape() {
  difference() {
    union() {
      difference() {
        ball();
        // Flat bezel. The screen is cut through this face.
        translate([-90, face_y, -90])
          cube([180, 90, 180]);
        translate([-90, -90, -130])
          cube([180, 180, 130 + flat_z]);
      }
      // Snap neck. It stands proud of the crown and is covered by the lid.
      translate([0, neck_y, neck_z0])
        cylinder(r = neck_r, h = rim_z - neck_z0, $fn = fn);
    }
  }
}

module inner_void() {
  intersection() {
    translate([0, ball_y, ball_z])
      sphere(r = ball_r - wall - 1.5, $fn = fn);
    translate([-70, -70, -70])
      cube([140, 70, 70 + neck_z0 - 6]);
  }
}

module pocket() {
  translate([-board_w / 2 - gap, -board_d - gap, -board_h / 2 - gap])
    cube([board_w + 2 * gap, board_d + gap + 0.15, board_h + 2 * gap]);
}

module chute() {
  // Straight drop from the mouth into the pocket. Stays behind the bezel
  // so it cannot open the front face above the screen.
  translate([-board_w / 2 - gap - 0.6, -board_d - gap - 0.6, 8])
    cube([board_w + 2 * gap + 1.2, board_d + gap + 0.8, rim_z]);
}

module mouth() {
  // Opens only where the neck exists, so the bore cannot cut the bezel.
  translate([0, neck_y, neck_z0 - 0.6])
    cylinder(r = neck_r - wall, h = rim_z - neck_z0 + 8, $fn = fn);
}

module window_cut() {
  // Straight opening through the bezel, with a short outer chamfer.
  translate([-window_w / 2, -4, -window_h / 2])
    cube([window_w, face_y + 10, window_h]);
  hull() {
    translate([-window_w / 2, face_y - 1.4, -window_h / 2])
      cube([window_w, 0.2, window_h]);
    translate([-window_w / 2 - 1.8, face_y + 0.6, -window_h / 2 - 1.3])
      cube([window_w + 3.6, 0.2, window_h + 2.6]);
  }
}

module x_slot(x0, x1, y, z, length, height) {
  hull()
    for (dz = [-1, 1] * max(0, (length - height) / 2))
      translate([x0, y, z + dz])
        rotate([0, 90, 0])
          cylinder(r = height / 2, h = x1 - x0, $fn = 28);
}

module usb_cut() {
  // Plug slot through the wall, then a short flare that stops above the power hole.
  x_slot(-70, -26.6, usb_y, usb_z, 11.0, 4.6);
  x_slot(-70, -42, usb_y, usb_z, 11.2, 5.2);
}

module power_cut() {
  translate([-70, power_y, power_z])
    rotate([0, 90, 0])
      cylinder(r = 4.5, h = 70 - 26.5, $fn = 36);
  translate([-70, power_y, power_z])
    rotate([0, 90, 0])
      cylinder(r = 5.6, h = 70 - 42, $fn = 36);
}

module reset_cut() {
  translate([reset_x, reset_y, -70])
    cylinder(r = 2.6, h = 70 - 26.7, $fn = 28);
}

module speaker_holes() {
  for (z = [-15:3.6:6.5])
    for (y = [-10.2:3.2:-5.6])
      translate([8, y, z])
        rotate([0, 90, 0])
          cylinder(r = 1.05, h = 55, $fn = 16);
}

module bead() {
  translate([0, neck_y, bead_z])
    rotate_extrude($fn = fn)
      polygon([
        [neck_r - 0.3, -bead_half - (bead_rise + 0.3)],
        [neck_r - 0.3, bead_half + (bead_rise + 0.3)],
        [neck_r + bead_rise, bead_half],
        [neck_r + bead_rise, -bead_half],
      ]);
}

module loop_2d() {
  difference() {
    circle(r = loop_in_w / 2 + loop_stock, $fn = 40);
    circle(r = loop_in_w / 2, $fn = 40);
  }
}

module loops() {
  // Two rings on the upper back of the ball. The lower arc is sunk into the
  // shell; the hole sits clear of the lid.
  for (x = [-loop_spread / 2, loop_spread / 2])
    translate([x, -48, 30])
      rotate([90, 0, 0])
        linear_extrude(loop_stock, center = true)
          loop_2d();
}

module body_solid() {
  difference() {
    union() {
      outer_shape();
      bead();
      loops();
    }
    inner_void();
    pocket();
    chute();
    mouth();
    window_cut();
    usb_cut();
    power_cut();
    reset_cut();
    speaker_holes();
  }
}

module lid_groove() {
  translate([0, neck_y, bead_z])
    rotate_extrude($fn = fn)
      polygon([
        [neck_r + lid_gap - 0.15, -bead_half - 1.6],
        [neck_r + lid_gap + bead_rise + 0.45, -bead_half - 0.35],
        [neck_r + lid_gap + bead_rise + 0.45, bead_half + 0.35],
        [neck_r + lid_gap - 0.15, bead_half + 1.6],
      ]);
}

module lid_slots() {
  for (a = [40, 140, 220, 320])
    rotate([0, 0, a])
      translate([neck_r + lid_gap - 0.8, -0.75, bead_z - 4.5])
        cube([skirt_t + 2.4, 1.5, 9]);
}

module pleated_crown() {
  difference() {
    union() {
      translate([0, neck_y, rim_z + 0.4])
        rotate_extrude($fn = fn)
          translate([neck_r - 6.2, 1.6])
            circle(r = 5.2, $fn = 28);
      translate([0, neck_y, rim_z - 6])
        scale([1, 1, 0.5])
          sphere(r = neck_r - 1.2, $fn = fn);
    }
    // Radial flutes across the crown. Each cutter dips into the dome.
    for (i = [0:rib_n - 1])
      rotate([0, 0, i * 360 / rib_n])
        translate([neck_r * 0.42, neck_y, rim_z + 6.5])
          cube([neck_r * 0.78, 1.7, 10], center = true);
  }
}

module lid_solid() {
  skirt_r = neck_r + lid_gap + skirt_t;
  union() {
    difference() {
      union() {
        translate([0, neck_y, rim_z - skirt_h])
          cylinder(r = skirt_r, h = skirt_h + 1.5, $fn = fn);
        pleated_crown();
      }
      translate([0, neck_y, rim_z - skirt_h - 2])
        cylinder(r = neck_r + lid_gap, h = skirt_h + 1, $fn = fn);
      lid_groove();
      lid_slots();
      for (a = [0, 180])
        rotate([0, 0, a])
          translate([skirt_r - 1.0, 0, rim_z - skirt_h + 1])
            sphere(r = 6.5, $fn = 24);
    }
    // Added after the hollow, so the skirt bore cannot erase it.
    // It lands just above the board and runs up into the crown.
    translate([0, -board_d / 2, board_h / 2 + 0.6])
      cylinder(r = 4.5, h = rim_z + 4 - (board_h / 2 + 0.6), $fn = 28);
  }
}

module preview() {
  color("#E4D3C8") body_solid();
  color("#2A2A2A") lid_solid();
  // The lit panel, so the opening reads as the screen.
  color("#8FE3F0")
    translate([-20.4, -0.55, -15.3])
      cube([40.8, 0.4, 30.6]);
}

if (part == "preview") preview();
if (part == "body") body_solid();
if (part == "lid") lid_solid();
if (part == "section")
  difference() {
    union() {
      preview();
      color("#7EB2C8") board_solid();
    }
    translate([0, -160, -160]) cube([160, 320, 320]);
  }
if (part == "fit_clash")
  intersection() {
    body_solid();
    board_solid();
  }
if (part == "fit_float")
  difference() {
    board_solid();
    union() {
      pocket();
      chute();
      mouth();
    }
  }
if (part == "fit_window")
  intersection() {
    body_solid();
    active_area();
  }
