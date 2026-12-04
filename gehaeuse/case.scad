// =============================================================================
//  Buddy -- Gehaeuse fuer Sunton ESP32-2432S024 (2.4", hochkant)
//
//  Alle Masse in mm.
//  GEMESSEN  = vom Benutzer am Board nachgemessen, gesichert.
//  MESSEN    = Schaetzung aus Fotos und Erfahrung, bitte pruefen.
//
//  Vor dem ersten grossen Druck part = "passtest" drucken (ca. 10 Minuten).
//  Der beantwortet alle MESSEN-Fragen auf einmal.
//
//  Ausrichtung: hochkant, USB-C unten, LED und Fotowiderstand oben.
//  Das Gesicht schaut ueber den Stromanschluss hinweg -- die Firmware
//  rendert in derselben Lage.
//
//  Rendern:
//    openscad -D 'part="front"' -o front.stl case.scad
// =============================================================================

part = "alle";      // "front" | "back" | "stand" | "passtest" | "alle"

/* [Platine] ---------------------------------------------------------------- */
pcb_w      = 43.3;   // GEMESSEN -- kurze Kante (Breite im Hochformat)
pcb_h      = 74.4;   // GEMESSEN -- lange Kante
pcb_t      = 1.6;    // GEMESSEN -- Platinendicke

/* [Display und Touchglas] -------------------------------------------------- */
// Das Glas liegt auf der Platinenvorderseite und steht seitlich oft ueber.
glass_w    = 43.3;   // MESSEN -- Breite des Glases
glass_h    = 59.6;   // GEMESSEN -- 74.4 minus Streifen oben 7.4 minus unten 7.4
glass_z    = 3.5;    // GEMESSEN -- Displaymodul allein, ohne Platine
glass_y    = 0.0;    // GEMESSEN -- beide Streifen 7.4 mm, Glas sitzt mittig

// Sichtbarer Bereich: 2.4" bei 240x320 und 0.153 mm Pixelabstand -- gerechnet.
view_w     = 36.72;
view_h     = 48.96;
view_y     = 2.3;    // MESSEN -- Versatz der Bildmitte nach oben (+Y)
                     //   Die aktive Flaeche sitzt nicht mittig im Glas: unten
                     //   liegt der Treiber mit dem Flexkabel darunter.
view_margin = 1.5;   // Fenster ringsum groesser als das Bild. Faengt einen
                     //   Fehler in view_y ab, ohne dass der Rahmen ins Bild
                     //   ragt -- lieber etwas Glas sehen als Pixel verdecken.

/* [Bauteile auf der Rueckseite] -------------------------------------------- */
back_z     = 6.1;    // GEMESSEN (abgeleitet) -- 11.2 Gesamtdicke minus
                     //   glass_z 3.5 minus pcb_t 1.6. Das hoechste Teil
                     //   hinten sind die JST-Buchsen, nicht das ESP32-Modul.
                     //   Die Summe glass_z + pcb_t + back_z = 11.2 ist
                     //   gemessen; nur ihre Aufteilung haengt an pcb_t.

/* [Oeffnungen -- Lage ab Platinenmitte] ------------------------------------
   KOORDINATEN: +Z zeigt nach hinten ins Gehaeuse, +Y nach oben.  Damit ist
   das System rechtshaendig und +X liegt fuer jemanden, der von VORNE auf
   das Display schaut, LINKS.  Anders gesagt: +X ist die Seite, die man in
   einem Foto der RUECKSEITE rechts sieht -- Positionen von dort also direkt
   uebernehmen und NICHT spiegeln.  Genau dieser Denkfehler hat die erste
   Fassung komplett spiegelverkehrt gemacht.                               */
usb_x      =  4.05;  // GEMESSEN -- Mitte USB-C 17.6 ab der Kante, die man
                     //   von vorne links sieht; Mitte liegt bei 21.65.
                     //   Fotogrammetrie aus der Rueckansicht: +3.45 -- passt.
usb_w      = 13.0;
usb_back   =  5.0;   // wie weit die Oeffnung hinter die Platine reicht

// Lage aus der Rueckansicht ausgemessen, kalibriert auf 43.3 x 74.4.
// microSD und die beiden JST-Buchsen liegen auf derselben Seite: +X.
sd_side    =  1;     // GEMESSEN
sd_y       = -2.8;   // GEMESSEN -- Slotmitte 2.8 mm unter Platinenmitte
sd_w       = 17.0;   // Slot misst 14.9, plus Spiel
sd_back    =  3.5;

// BOOT und RST sitzen NICHT an der Kante, sondern auf der Rueckseite rund
// 3 mm innen. Ein Schlitz in der Seitenwand wuerde sie nicht erreichen --
// sie bekommen deshalb eine Oeffnung im Deckel.
btn_lid    = true;
btn_x      = -18.6;  // GEMESSEN -- gleiche Seite wie Akku und Lautsprecher
btn_y      = 22.0;   // GEMESSEN
btn_lid_w  =  9.0;
btn_lid_h  = 11.0;

jst_side   =  1;     // GEMESSEN -- CN1 und P3, gleiche Seite wie microSD
jst_y      = 20.2;   // GEMESSEN
jst_w      = 23.0;   // Paar misst 20.8, plus Spiel
jst_back   =  6.5;   // die JST-Buchsen sind die hoechsten Teile

// Akku- und Lautsprecheranschluss, gegenueberliegende Seite
bat_side   = -1;     // GEMESSEN
bat_y      = -18.8;  // GEMESSEN
bat_w      = 26.0;
bat_back   =  6.5;

/* [Lichtschlitz fuer Fotowiderstand und RGB-LED] --------------------------- */
// Beide sitzen auf der Platinenvorderseite oberhalb des Glases.
light_slot = true;
light_y    = 33.5;   // MESSEN -- Versatz nach oben; der Streifen ueber dem
                     //   Glas reicht jetzt von 29.8 bis 37.2
light_w    = 30.0;   // breiter Schlitz, erwischt LED links und LDR rechts
light_h    =  3.5;

/* [Befestigungsloecher] ----------------------------------------------------
   Aus der Masszeichnung des Herstellers (referenz/Dimensions.png):
   Ø3.2 (R1.6), Lochmitte 3.20 von jeder Kante, Raster 68.00 x 36.50.
   screws = true schraubt die Platine fest statt sie nur zu klemmen.
   Vorgabe false: die Abstandshuelsen im Deckel sitzen dicht an LED und
   Fotowiderstand, das ist ohne Probedruck nicht abgesichert.              */
screws      = false;
hole_inset  = 3.2;   // GEMESSEN -- Lochmitte ab Plattenkante
hole_d      = 3.2;   // GEMESSEN -- Lochdurchmesser
boss_d      = 5.0;   // Pfeiler im Vorderteil
pilot_d     = 1.7;   // Kernloch fuer M2-Blechschraube
sleeve_d    = 4.0;   // Auflagepunkt bzw. Abstandshuelse im Deckel
clear_d     = 2.6;   // Durchgang fuer den M2-Schaft
head_d      = 4.2;   // Senkung fuer den Schraubenkopf
head_z      = 1.2;

/* [Gehaeuse] --------------------------------------------------------------- */
wall       = 2.0;    // Seitenwand
bezel_t    = 1.8;    // Rahmen vor dem Glas
gap        = 0.35;   // Spiel ringsum -- bei strammem Sitz auf 0.5 erhoehen
corner_r   = 4.0;
lid_t      = 2.0;    // Rueckdeckel
lid_fit    = 0.9;
lid_play   = 0.20;
vent       = true;   // Lueftungsschlitze im Deckel
spk_holes  = true;   // Lochraster fuer den Lautsprecher
spk_x      =  0;
spk_y      = -24;

/* [Standfuss] -------------------------------------------------------------- */
tilt       = 15;     // Neigung in Grad
stand_grip = 10;     // wie tief das Geraet in der Nut steckt
stand_deep = 50;     // Tiefe der Grundflaeche
stand_wall = 3.0;

/* [Qualitaet] -------------------------------------------------------------- */
$fn = 64;
eps = 0.01;

// =============================================================================
// Abgeleitete Masse
in_w  = pcb_w + 2 * gap;
in_h  = pcb_h + 2 * gap;
out_w = in_w + 2 * wall;
out_h = in_h + 2 * wall;
depth = bezel_t + glass_z + pcb_t + back_z + lid_t;

win_w = view_w + 2 * view_margin;
win_h = view_h + 2 * view_margin;

// Wie weit der Rahmen ringsum aufs Glas greift.
bezel_in = (glass_w - win_w) / 2;
assert(bezel_in >= 1.5,
       "Rahmen zu schmal: Fenster zu gross oder glass_w zu klein");
assert(abs((glass_z + pcb_t + back_z) - 11.2) < 0.3,
       "glass_z + pcb_t + back_z weicht von der gemessenen Gesamtdicke 11.2 ab");
assert(!light_slot || light_y + light_h / 2 <= out_h / 2 - 3,
       "Lichtschlitz zu weit oben -- unter 3 mm Rand");
assert(!light_slot || light_y - light_h / 2 >= glass_y + glass_h / 2 + 0.5,
       "Lichtschlitz ueberlappt das Glas");

// Vorderseite der Platine im Gehaeuse
z_pcb = bezel_t + glass_z;

// Kantenausschnitt. Reicht von 0.8 mm vor der Platine bis "back" dahinter --
// so sitzt die Oeffnung am Stecker und nicht auf der Platinenmitte.
// side: 0 = Unterkante, -1 = links, +1 = rechts (von vorne gesehen).
module edge_cut(width, back, pos, side) {
  z0 = z_pcb - 0.8;
  // nie in den Falz hinein, sonst verliert der Deckel seine Auflage
  z1 = min(z_pcb + pcb_t + back, depth - lid_t);
  if (side == 0)
    translate([pos, -out_h / 2, (z0 + z1) / 2])
      cube([width, 3 * wall, z1 - z0], center = true);
  else
    translate([side * out_w / 2, pos, (z0 + z1) / 2])
      cube([3 * wall, width, z1 - z0], center = true);
}

// Die Rastnasen des Deckels sitzen bei +/- in_h/4. Faellt eine davon in einen
// Seitenausschnitt, hat sie nichts zum Greifen -- hier nur melden, nicht
// abbrechen, denn die Lage der Buchsen ist noch geschaetzt.
// Die Rastnasen sitzen jetzt an der Unterkante bei x = +/-17. Dort liegt
// auch der USB-Ausschnitt -- hier pruefen, ob sie sich ins Gehege kommen.
for (sx = [-1, 1])
  if (abs(sx * 17 - usb_x) < usb_w / 2 + 1.5)
    echo(str("HINWEIS: Rastnase bei x=", sx * 17,
             " liegt im USB-Ausschnitt -- usb_x oder Nasenposition anpassen"));

// Deckelsitz: Falz am hinteren Rand, der Deckel schliesst buendig ab.
seat_w = in_w + 2 * lid_fit;
seat_h = in_h + 2 * lid_fit;
pad_h  = back_z - 0.5;          // Auflagepunkte enden knapp vor der Platine

// Der Falz darf NICHT in den Bauteilraum ragen. Vorher lag er 3.5 mm tief
// darin: die Buchsen bekamen zu wenig Platz und die Rippen stiessen gegen
// die Platine. Diese beiden Zeilen halten das fest.
assert(depth - lid_t >= z_pcb + pcb_t + back_z - 0.01,
       "Deckelsitz ragt in den Bauteilraum");
assert(depth - lid_t - pad_h >= z_pcb + pcb_t,
       "Auflagepunkte des Deckels stossen gegen die Platine");

// Die Auflagepunkte muessen neben den hohen Bauteilen liegen. Das ESP32-Modul
// reicht bis x = +14.5, deshalb hier pruefen, dass der Rand des Auflagepunktes
// daran vorbeigeht.
assert(hole_x - sleeve_d / 2 > 14.5,
       "Auflagepunkt ueberlappt das ESP32-Modul -- sleeve_d verkleinern");
assert(hole_y - sleeve_d / 2 > jst_y + jst_w / 2,
       "Auflagepunkt ueberlappt die obere JST-Buchse -- sleeve_d verkleinern");

// Lochmitten, von der Platinenmitte aus
hole_x = pcb_w / 2 - hole_inset;
hole_y = pcb_h / 2 - hole_inset;

module at_holes() {
  for (sx = [-1, 1], sy = [-1, 1]) translate([sx * hole_x, sy * hole_y, 0]) children();
}

// Passmasse fuer check.py. OpenSCAD kann keine Datei schreiben, also werden
// sie bei jedem Rendern ausgegeben und dort wieder eingelesen. So laesst sich
// pruefen, ob Vorderteil und Deckel aus demselben Stand stammen.
echo(str("MASSE",
         " depth=", depth,
         " lid_t=", lid_t,
         " seat_w=", seat_w, " seat_h=", seat_h,
         " lid_w=", seat_w - 2 * lid_play, " lid_h=", seat_h - 2 * lid_play,
         " pad_h=", pad_h,
         " free_back=", depth - lid_t - (z_pcb + pcb_t)));

module rrect(w, h, r) {
  offset(r = r) square([max(w - 2 * r, 0.01), max(h - 2 * r, 0.01)], center = true);
}

// -----------------------------------------------------------------------------
// Vorderteil: Schale mit Rahmen, Fenster, Glas- und Platinentasche.
// Druckt mit der Rahmenseite nach unten, ohne Stuetzen.
// Z = 0 ist die Rahmenaussenseite, +Z zeigt nach hinten.
// -----------------------------------------------------------------------------
module front() {
  difference() {
    // Alles, was Material HINZUFUEGT, steht in dieser union.
    // Alles danach wird abgezogen. Diese Trennung ist der ganze Trick --
    // rutscht ein Ausschnitt in die union, entsteht ein Vollklotz.
    union() {
      linear_extrude(depth) rrect(out_w, out_h, corner_r);
      // Pfeiler bis zur Platinenvorderseite, hier greift die Schraube
      if (screws)
        at_holes() translate([0, 0, bezel_t]) cylinder(h = glass_z, d = boss_d);
    }

    // Fenster
    translate([0, view_y, -eps])
      linear_extrude(bezel_t + 2 * eps) rrect(win_w, win_h, 1.5);

    // Glastasche -- die Rahmenflaeche haelt das Glas
    translate([0, glass_y, bezel_t])
      linear_extrude(glass_z + eps) rrect(glass_w + 2 * gap, glass_h + 2 * gap, 1.0);

    // Platinentasche
    translate([0, 0, z_pcb])
      linear_extrude(pcb_t + back_z + eps) rrect(in_w, in_h, 1.5);

    // Falz fuer den Deckel, ganz am hinteren Rand
    translate([0, 0, depth - lid_t])
      linear_extrude(lid_t + eps) rrect(seat_w, seat_h, 1.5);

    // Griffmulde, damit sich der Deckel wieder abheben laesst
    translate([0, -out_h / 2 + 1.0, depth - lid_t / 2])
      cube([14, 6, lid_t + 2 * eps], center = true);

    // --- Kantenoeffnungen, jeweils am Stecker ausgerichtet ----------------
    edge_cut(usb_w, usb_back, usb_x,  0);
    edge_cut(sd_w,  sd_back,  sd_y,   sd_side);
    edge_cut(jst_w, jst_back, jst_y,  jst_side);
    edge_cut(bat_w, bat_back, bat_y,  bat_side);

    // Licht fuer Fotowiderstand und RGB-LED
    if (light_slot)
      translate([0, light_y, -eps])
        linear_extrude(bezel_t + 2 * eps) rrect(light_w, light_h, 1.0);

    // Kernloch: bis 0.6 mm vor die Rahmenaussenseite, nicht hindurch
    if (screws)
      at_holes() translate([0, 0, 0.6]) cylinder(h = glass_z + bezel_t, d = pilot_d);
  }
}

// -----------------------------------------------------------------------------
// Rueckdeckel: haelt die Platine gegen die Glasschulter, rastet seitlich ein.
// Druckt flach, Aussenseite nach unten.
// -----------------------------------------------------------------------------
module back() {
  difference() {
    union() {
      linear_extrude(lid_t) rrect(seat_w - 2 * lid_play, seat_h - 2 * lid_play, 1.5);
      // Auflagepunkte an den vier Befestigungsloechern.
      //
      // Vorher liefen hier zwei Rippen quer ueber die ganze Breite. Die
      // sassen auf den Bauteilen: das ESP32-Modul reicht von +10.6 bis
      // +34.8 mm, unten stehen USB-C und die JST-Buchsen an der Kante.
      // Blank ist die Platine nur rund um die Befestigungsloecher -- genau
      // dafuer sind sie da.
      at_holes() translate([0, 0, lid_t]) cylinder(h = pad_h, d = sleeve_d);
    }
    if (vent)
      for (i = [-3 : 3])
        translate([i * 5, 14, -eps])
          linear_extrude(lid_t + 2 * eps) rrect(2.2, 22, 1.0);
    if (screws)
      at_holes() {
        translate([0, 0, -eps]) cylinder(h = lid_t + back_z + 1, d = clear_d);
        translate([0, 0, -eps]) cylinder(h = head_z, d = head_d);
      }
    if (btn_lid)
      translate([btn_x, btn_y, -eps])
        linear_extrude(lid_t + 2 * eps) rrect(btn_lid_w, btn_lid_h, 2.5);
    if (spk_holes)
      for (ax = [-1.5 : 1 : 1.5], ay = [-1.5 : 1 : 1.5])
        translate([spk_x + ax * 3.2, spk_y + ay * 3.2, -eps])
          cylinder(h = lid_t + 2 * eps, d = 1.8, $fn = 12);
  }
}

// -----------------------------------------------------------------------------
// Standfuss: Keil mit geneigter Nut, das Geraet wird nur hineingestellt.
// Hinten ein Kanal fuer das USB-Kabel. Druckt mit der Grundflaeche nach unten.
// -----------------------------------------------------------------------------
module stand() {
  slot_w = depth + 0.6;
  w      = out_w + 2 * stand_wall;
  D      = stand_deep;
  Hb     = stand_grip + 9;      // Hoehe hinten
  Hf     = 5;                   // Hoehe vorne

  // Seitenprofil in der YZ-Ebene: 2D-x = Tiefe (hinten positiv), 2D-y = Hoehe.
  module side_profile() {
    difference() {
      polygon([[-D / 2, 0], [D / 2, 0], [D / 2, Hb], [-D / 2, Hf]]);
      translate([0, Hb - stand_grip])
        rotate(-tilt) translate([-slot_w / 2, 0]) square([slot_w, stand_grip + 30]);
    }
  }

  difference() {
    rotate([90, 0, 90]) linear_extrude(height = w, center = true) side_profile();
    // Kabelkanal vom Nutgrund nach hinten heraus
    translate([usb_x, D / 4 + 1, 4.5])
      cube([usb_w + 4, D / 2, 9], center = true);
    // Materialersparnis unten; steht auf einem umlaufenden Rand
    translate([0, 0, -eps]) linear_extrude(2.5) rrect(w - 4 * stand_wall, D - 16, 3);
  }
}

// -----------------------------------------------------------------------------
// Passtest: 3 mm flacher Ring mit allen Oeffnungen. Die Platine muss sauber
// hineinfallen und jede Buchse frei liegen.
// -----------------------------------------------------------------------------
module passtest() {
  t = 3.0;
  difference() {
    linear_extrude(t) rrect(out_w, out_h, corner_r);
    translate([0, 0, -eps]) linear_extrude(t + 2 * eps) rrect(in_w, in_h, 1.5);
    // BOOT und RST sitzen im Deckel, nicht an der Kante -- hier nicht pruefbar
    for (c = [[usb_w, usb_x, 0], [sd_w, sd_y, sd_side],
              [jst_w, jst_y, jst_side], [bat_w, bat_y, bat_side]])
      if (c[2] == 0) translate([c[1], -out_h / 2, t / 2])
                       cube([c[0], 3 * wall, t + 2], center = true);
      else           translate([c[2] * out_w / 2, c[1], t / 2])
                       cube([3 * wall, c[0], t + 2], center = true);
  }
}

// =============================================================================
if (part == "front")         front();
else if (part == "back")     back();
else if (part == "stand")    stand();
else if (part == "passtest") passtest();
else {
  front();
  translate([out_w + 8, 0, 0]) back();
  translate([-(out_w + 24), 0, 0]) stand();
  translate([0, out_h + 12, 0]) passtest();
}
