// Layered paths adapted from the six supplied SVG drawings.
// Coordinates stay in the artists' 350-unit space. No keyboard or mouse
// geometry is imported. The live input devices are drawn independently.
void illustration(int pet, int part, const Look &l, const Frame &f, U body, U tail) {
  switch (pet) {
  case 1: { // Dog
    if (part == Head) {
      auto ear = g.Save();
      pivot(181, 101, f.flick * 2.6f + f.roll * .4f);
      shape({M,  134, 67, C,  114, 29, 93,  36, 76,  57, C,   60,  80,  38, 114,
             44, 138, C,  50, 164, 78, 168, 96, 147, Q,  116, 119, 134, 67, Z},
            l.ear, 2.5, 0x9b684e, none, 255);
      shape({M,   225, 64,  C,   246, 29,  267, 36,  286, 62,  C,   311, 96,
             321, 126, 310, 148, C,   298, 168, 269, 159, 253, 137, Z},
            l.ear, 2.5, 0x9b684e, none, 255);
      shape({M, 82, 65, Q, 50, 110, 53, 132}, none, 3, 0xd6a080, none, 255);
      shape({M, 275, 57, Q, 305, 100, 305, 124}, none, 3, 0xd6a080, none, 255);
      g.Restore(ear);
      shape({M,   95, 123, C,   95,  75,  134, 49,  181, 51,  C,   229, 49,  268, 78,  268,
             123, C,  269, 174, 232, 203, 182, 205, C,   129, 203, 95,  177, 95,  123, Z},
            (l.fur == 0xdca170 ? 0xffd1a0 : mix(l.fur, white, 18)), 2.7, mix(l.fur, ink, 39), l.fur,
            255);
      auto crop = g.Save();
      mask({M,   95, 123, C,   95,  75,  134, 49,  181, 51,  C,   229, 49,  268, 78,  268,
            123, C,  269, 174, 232, 203, 182, 205, C,   129, 203, 95,  177, 95,  123, Z});
      shape({M,   168, 110, Q,   177, 72,  188, 87, Q,   196, 92,  196, 124, C,   204, 149, 213, 153,
             226, 164, Q,   243, 194, 181, 204, Q,  125, 194, 141, 171, Q,   165, 148, 168, 110, Z},
            l.mark, 0, 0x22202b, none, 255);
      coatDetail(l);
      g.Restore(crop);
      luminousEye(l, f, 137, 133, -1);
      luminousEye(l, f, 226, 133, 1);
      shape({M, 173, 158, Q, 181, 153, 189, 158, Q, 192, 161, 182, 167, Q, 173, 165, 173, 158, Z},
            tone(l.nose, 0x332633), 0, 0x22202b, none, 255);
      smile(f, 182, 167, 0x48303c);
      if (!f.sleep && !f.upset && !f.pet) {
        shape({M, 176, 174, Q, 182, 176, 190, 174, Q, 193, 191, 182, 191, Q, 172, 191, 176, 174, Z},
              0xe78f99, 1.6, 0x543442, none, 255);
        shape({M, 182, 178, L, 182, 186}, none, 1.1, 0xc97683, none, 255);
      }
    } else if (part == Torso) {
      shape({M,   130, 196, Q,   179, 181, 231, 196, Q,  265, 220, 270, 268, Q,   269, 288,
             239, 292, L,   124, 291, Q,   93,  287, 96, 265, Q,   99,  222, 130, 196, Z},
            (body == 0xdca170 ? 0xe6b17f : mix(body, white, 18)), 2.4, mix(body, ink, 39), body, 255);
      shape({M,   160, 217, Q,   180, 199, 199, 217, Q,   220, 240, 221,
             281, Q,   181, 293, 141, 278, Q,   141, 243, 160, 217, Z},
            tone(l.chest, l.mark), 0, 0x22202b, none, 242);
      shape({O, 125, 274, 24, 17},
            (tone(l.feet, body) == 0xdca170 ? 0xe6b17f : mix(tone(l.feet, body), white, 18)), 1.7,
            mix(tone(l.feet, body), ink, 39), tone(l.feet, body), 255);
      shape({O, 238, 274, 24, 17},
            (tone(l.feet, body) == 0xdca170 ? 0xe6b17f : mix(tone(l.feet, body), white, 18)), 1.7,
            mix(tone(l.feet, body), ink, 39), tone(l.feet, body), 255);
    } else if (part == Mantle) {
      shape({M,   128, 190, Q,   180, 211, 234, 190, Q,   263, 214, 282, 244, Q,   291, 257, 269,
             264, Q,   235, 279, 206, 240, Q,   194, 225, 182, 220, Q,   168, 225, 155, 245, Q,
             128, 278, 94,  264, Q,   77,  259, 84,  245, Q,   101, 217, 128, 190, Z},
            0xbd936d, 2, 0x9b684e, 0x997051, 255);
      shape({M,   89, 250, Q,   116, 275, 145, 245, Q,   166, 224, 181,
             212, Q,  200, 225, 218, 246, Q,   249, 272, 278, 250},
            none, 6, 0xffe4c4, none, 255);
      shape({M, 125, 199, Q, 182, 233, 238, 199}, none, 3.2, 0xffe4c4, none, 255);
      shape({M, 99, 243, Q, 117, 223, 135, 216, M, 229, 216, Q, 251, 229, 266, 246}, none, 1.2,
            0xffffff, none, 40);
      shape({M, 125, 191, Q, 181, 210, 238, 190, L, 244, 203, Q, 182, 231, 120, 203, Z}, 0xbd936d, 2.4,
            0xffe4c4, 0x997051, 255);
      {
        auto transform = g.Save();
        g.TranslateTransform(181, 220);
        g.ScaleTransform(0.95, 0.95);
        shape({O, 0, 4, 9, 7}, 0xf3ddbc, 0, 0x22202b, none, 255);
        shape({O, -10, -5, 4, 5}, 0xf3ddbc, 0, 0x22202b, none, 255);
        shape({O, -3, -10, 4, 5}, 0xf3ddbc, 0, 0x22202b, none, 255);
        shape({O, 5, -10, 4, 5}, 0xf3ddbc, 0, 0x22202b, none, 255);
        shape({O, 12, -5, 4, 5}, 0xf3ddbc, 0, 0x22202b, none, 255);
        g.Restore(transform);
      }
      shape({M,   118, 225, Q,   120, 230, 125, 232, Q,   120, 234, 118,
             239, Q,   116, 234, 111, 232, Q,   116, 230, 118, 225, Z},
            0xffe4c4, 0, 0x22202b, none, 255);
    } else if (part == Tail) {
      shape({M,   258, 266, Q, 303, 252, 302, 220, Q, 277, 216, 282, 197, Q, 288,
             176, 310, 182, Q, 333, 190, 331, 221, Q, 324, 263, 286, 276, Z},
            (tail == 0xdca170 ? 0xffd1a0 : mix(tail, white, 18)), 2, mix(tail, ink, 39), tail, 255);
    }
    break;
  }
  case 2: { // Fox
    if (part == Head) {
      auto ear = g.Save();
      pivot(181, 101, f.flick * 2.6f + f.roll * .4f);
      shape({M, 105, 110, Q, 89, 73, 103, 22, Q, 111, 6, 152, 55, L, 173, 91, Z}, 0x332b3b, 2.8,
            0x844938, none, 255);
      shape({M, 214, 82, Q, 245, 28, 263, 20, Q, 284, 13, 277, 88, L, 262, 116, Z}, 0x332b3b, 2.8,
            0x844938, none, 255);
      shape({M, 111, 84, Q, 103, 57, 112, 35, Q, 133, 49, 149, 73, Z}, l.ear, 0, 0x22202b, none, 255);
      shape({M, 242, 72, Q, 256, 44, 268, 36, Q, 273, 61, 262, 88, Z}, l.ear, 0, 0x22202b, none, 255);
      g.Restore(ear);
      shape({M,   77,  150, Q,   91,  142, 101, 119, C,   117, 82,  146, 65,  181, 65,
             Q,   222, 65,  248, 91,  Q,   269, 114, 284, 145, L,   293, 151, Q,   268,
             174, 237, 188, Q,   181, 216, 125, 189, Q,   95,  178, 77,  150, Z},
            (l.fur == 0xe8793c ? 0xffb064 : mix(l.fur, white, 18)), 2.7, mix(l.fur, ink, 39), l.fur,
            255);
      auto crop = g.Save();
      mask({M,   77,  150, Q,   91,  142, 101, 119, C,   117, 82,  146, 65,  181, 65,
            Q,   222, 65,  248, 91,  Q,   269, 114, 284, 145, L,   293, 151, Q,   268,
            174, 237, 188, Q,   181, 216, 125, 189, Q,   95,  178, 77,  150, Z});
      shape({M,   73,  147, Q, 121, 167, 148, 151, Q, 172, 140, 181, 163, Q,   198,
             144, 221, 151, Q, 253, 166, 293, 147, L, 290, 217, L,   73,  219, Z},
            l.mark, 0, 0x22202b, none, 255);
      coatDetail(l);
      g.Restore(crop);
      luminousEye(l, f, 137, 135, -1);
      luminousEye(l, f, 227, 135, 1);
      shape({M, 173, 158, Q, 181, 153, 189, 158, Q, 192, 161, 182, 167, Q, 173, 165, 173, 158, Z},
            tone(l.nose, 0x332633), 0, 0x22202b, none, 255);
      smile(f, 182, 167, 0x48303c);
      shape({M, 104, 151, L, 77,  146, M, 105, 159, L, 75,  160, M, 106, 167, L, 82,  173,
             M, 260, 151, L, 283, 143, M, 258, 159, L, 287, 159, M, 258, 167, L, 280, 174},
            none, 1.65, 0xfce9dc, none, 255);
    } else if (part == Torso) {
      shape({M,   130, 196, Q,   179, 181, 231, 196, Q,  265, 220, 270, 268, Q,   269, 288,
             239, 292, L,   124, 291, Q,   93,  287, 96, 265, Q,   99,  222, 130, 196, Z},
            (body == 0xe8793c ? 0xec8b49 : mix(body, white, 18)), 2.4, mix(body, ink, 39), body, 255);
      shape({M,   160, 217, Q,   180, 199, 199, 217, Q,   220, 240, 221,
             281, Q,   181, 293, 141, 278, Q,   141, 243, 160, 217, Z},
            tone(l.chest, l.mark), 0, 0x22202b, none, 242);
      shape({O, 125, 274, 24, 17},
            (tone(l.feet, body) == 0xe8793c ? 0xec8b49 : mix(tone(l.feet, body), white, 18)), 1.7,
            mix(tone(l.feet, body), ink, 39), tone(l.feet, body), 255);
      shape({O, 238, 274, 24, 17},
            (tone(l.feet, body) == 0xe8793c ? 0xec8b49 : mix(tone(l.feet, body), white, 18)), 1.7,
            mix(tone(l.feet, body), ink, 39), tone(l.feet, body), 255);
    } else if (part == Mantle) {
      shape({M,   128, 190, Q,   180, 211, 234, 190, Q,   263, 214, 282, 244, Q,   291, 257, 269,
             264, Q,   235, 279, 206, 240, Q,   194, 225, 182, 220, Q,   168, 225, 155, 245, Q,
             128, 278, 94,  264, Q,   77,  259, 84,  245, Q,   101, 217, 128, 190, Z},
            0xad666d, 2, 0x844938, 0x823f52, 255);
      shape({M,   89, 250, Q,   116, 275, 145, 245, Q,   166, 224, 181,
             212, Q,  200, 225, 218, 246, Q,   249, 272, 278, 250},
            none, 6, 0xe6bd95, none, 255);
      shape({M, 125, 199, Q, 182, 233, 238, 199}, none, 3.2, 0xe6bd95, none, 255);
      shape({M, 99, 243, Q, 117, 223, 135, 216, M, 229, 216, Q, 251, 229, 266, 246}, none, 1.2,
            0xffffff, none, 40);
      shape({M, 125, 191, Q, 181, 210, 238, 190, L, 244, 203, Q, 182, 231, 120, 203, Z}, 0xad666d, 2.4,
            0xe6bd95, 0x823f52, 255);
      shape({O, 181, 212, 6, 6}, 0xe6bd95, 1, 0x9e6951, none, 255);
      shape({M,   121, 226, Q,   123, 234, 131, 236, Q,   123, 238, 121,
             246, Q,   119, 238, 111, 236, Q,   119, 234, 121, 226, Z},
            0xe6bd95, 0, 0x22202b, none, 255);
      shape({M,   238, 221, Q,   240, 230, 249, 232, Q,   240, 234, 238,
             243, Q,   236, 234, 227, 232, Q,   236, 230, 238, 221, Z},
            0xe6bd95, 0, 0x22202b, none, 255);
    } else if (part == Tail) {
      shape({M,   253, 270, C,   278, 243, 274, 193, 303, 171, C,   316, 160, 330, 155,
             343, 158, C,   323, 186, 343, 232, 310, 259, Q,   283, 281, 253, 270, Z},
            (tail == 0xe8793c ? 0xffb064 : mix(tail, white, 18)), 2.2, mix(tail, ink, 39), tail, 255);
      shape({M, 294, 183, Q, 318, 157, 343, 158, Q,   334, 172, 333, 204,
             L, 319, 196, L, 307, 201, L,   310, 188, L,   299, 193, Z},
            0xfff1e4, 0, 0x22202b, none, 255);
    }
    break;
  }
  case 4: { // Rabbit
    if (part == Head) {
      auto ear = g.Save();
      pivot(181, 101, f.flick * 2.6f + f.roll * .4f);
      shape({M, 119, 112, Q, 100, 63, 113, 26, Q, 121, 4, 139, 6, Q, 174, 9, 157, 68, L, 147, 111, Z},
            (l.fur == 0xf7e4df ? 0xfff7eb : mix(l.fur, white, 18)), 2.8, mix(l.fur, ink, 39), l.fur,
            255);
      shape({M, 224, 104, Q, 224, 67, 247, 31, Q, 266, 5, 285, 17, Q, 307, 36, 272, 79, L, 257, 120, Z},
            (l.fur == 0xf7e4df ? 0xfff7eb : mix(l.fur, white, 18)), 2.8, mix(l.fur, ink, 39), l.fur,
            255);
      shape({M, 127, 83, Q, 119, 50, 128, 24, Q, 135, 11, 143, 24, Q, 151, 43, 140, 83, Z}, l.ear, 0,
            0x22202b, none, 255);
      shape({M, 246, 83, Q, 250, 49, 273, 31, Q, 291, 22, 281, 44, L, 260, 91, Z}, l.ear, 0, 0x22202b,
            none, 255);
      g.Restore(ear);
      shape({M, 98,  127, C,   102, 82, 138, 65,  178, 65,  C, 225, 65,  257, 88,  267, 126,
             Q, 279, 172, 241, 194, Q,  179, 218, 124, 194, Q, 91,  175, 98,  127, Z},
            (l.fur == 0xf7e4df ? 0xfff7eb : mix(l.fur, white, 18)), 2.7, mix(l.fur, ink, 39), l.fur,
            255);
      auto crop = g.Save();
      mask({M, 98,  127, C,   102, 82, 138, 65,  178, 65,  C, 225, 65,  257, 88,  267, 126,
            Q, 279, 172, 241, 194, Q,  179, 218, 124, 194, Q, 91,  175, 98,  127, Z});
      shape({O, 114, 166, 12, 7}, 0xf0b4b7, 0, 0x22202b, none, 198);
      shape({O, 250, 166, 12, 7}, 0xf0b4b7, 0, 0x22202b, none, 198);
      coatDetail(l);
      g.Restore(crop);
      luminousEye(l, f, 140, 136, -1);
      luminousEye(l, f, 225, 136, 1);
      shape({M, 173, 158, Q, 181, 153, 189, 158, Q, 192, 161, 182, 167, Q, 173, 165, 173, 158, Z},
            tone(l.nose, 0xd98b9d), 0, 0x22202b, none, 255);
      smile(f, 182, 167, 0x48303c);
      shape({M, 104, 151, L, 77,  146, M, 105, 159, L, 75,  160, M, 106, 167, L, 82,  173,
             M, 260, 151, L, 283, 143, M, 258, 159, L, 287, 159, M, 258, 167, L, 280, 174},
            none, 1.65, 0xbb9290, none, 255);
    } else if (part == Torso) {
      shape({M,   130, 196, Q,   179, 181, 231, 196, Q,  265, 220, 270, 268, Q,   269, 288,
             239, 292, L,   124, 291, Q,   93,  287, 96, 265, Q,   99,  222, 130, 196, Z},
            (body == 0xf7e4df ? 0xf8e7de : mix(body, white, 18)), 2.4, mix(body, ink, 39), body, 255);
      shape({M,   160, 217, Q,   180, 199, 199, 217, Q,   220, 240, 221,
             281, Q,   181, 293, 141, 278, Q,   141, 243, 160, 217, Z},
            tone(l.chest, l.mark), 0, 0x22202b, none, 242);
      shape({O, 125, 274, 24, 17},
            (tone(l.feet, body) == 0xf7e4df ? 0xf8e7de : mix(tone(l.feet, body), white, 18)), 1.7,
            mix(tone(l.feet, body), ink, 39), tone(l.feet, body), 255);
      shape({O, 238, 274, 24, 17},
            (tone(l.feet, body) == 0xf7e4df ? 0xf8e7de : mix(tone(l.feet, body), white, 18)), 1.7,
            mix(tone(l.feet, body), ink, 39), tone(l.feet, body), 255);
    } else if (part == Mantle) {
      shape({M,   128, 190, Q,   180, 211, 234, 190, Q,   263, 214, 282, 244, Q,   291, 257, 269,
             264, Q,   235, 279, 206, 240, Q,   194, 225, 182, 220, Q,   168, 225, 155, 245, Q,
             128, 278, 94,  264, Q,   77,  259, 84,  245, Q,   101, 217, 128, 190, Z},
            0xefaeb4, 2, 0xaa8f99, 0xcf7e93, 255);
      shape({M,   89, 250, Q,   116, 275, 145, 245, Q,   166, 224, 181,
             212, Q,  200, 225, 218, 246, Q,   249, 272, 278, 250},
            none, 6, 0xfff0d1, none, 255);
      shape({M, 125, 199, Q, 182, 233, 238, 199}, none, 3.2, 0xfff0d1, none, 255);
      shape({M, 99, 243, Q, 117, 223, 135, 216, M, 229, 216, Q, 251, 229, 266, 246}, none, 1.2,
            0xffffff, none, 40);
      shape({M, 125, 191, Q, 181, 210, 238, 190, L, 244, 203, Q, 182, 231, 120, 203, Z}, 0xefaeb4, 2.4,
            0xfff0d1, 0xcf7e93, 255);
      shape({M, 181, 215, C,   162, 194, 142, 211, 157, 221, Q,   167, 227, 181, 215,
             C, 198, 191, 220, 210, 205, 221, Q,   194, 227, 181, 215, M,   181, 219,
             Q, 176, 236, 165, 244, M,   184, 220, Q,   192, 235, 194, 243},
            none, 5, 0xfff0d1, none, 255);
      shape({O, 181, 215, 5, 5}, 0xfff0d1, 0, 0x22202b, none, 255);
      {
        auto transform = g.Save();
        pivot(238, 237, 0);
        shape({O, 238, 228, 4.2f, 6}, 0xfff0d1, 0, 0x22202b, none, 255);
        g.Restore(transform);
      }
      {
        auto transform = g.Save();
        pivot(238, 237, 72);
        shape({O, 238, 228, 4.2f, 6}, 0xfff0d1, 0, 0x22202b, none, 255);
        g.Restore(transform);
      }
      {
        auto transform = g.Save();
        pivot(238, 237, 144);
        shape({O, 238, 228, 4.2f, 6}, 0xfff0d1, 0, 0x22202b, none, 255);
        g.Restore(transform);
      }
      {
        auto transform = g.Save();
        pivot(238, 237, 216);
        shape({O, 238, 228, 4.2f, 6}, 0xfff0d1, 0, 0x22202b, none, 255);
        g.Restore(transform);
      }
      {
        auto transform = g.Save();
        pivot(238, 237, 288);
        shape({O, 238, 228, 4.2f, 6}, 0xfff0d1, 0, 0x22202b, none, 255);
        g.Restore(transform);
      }
      shape({O, 238, 237, 3.5f, 3.5f}, 0xe5ab9f, 0, 0x22202b, none, 255);
      shape({M,   120, 234, Q,   122, 239, 127, 241, Q,   122, 243, 120,
             248, Q,   118, 243, 113, 241, Q,   118, 239, 120, 234, Z},
            0xfff0d1, 0, 0x22202b, none, 255);
    } else if (part == Tail) {
      shape({O, 284, 252, 23, 26}, tail, 2, 0xaa8f99, none, 255);
      shape({O, 277, 244, 13, 15}, mix(tail, white, 60), 0, 0x22202b, none, 255);
    }
    break;
  }
  case 5: { // Bear
    if (part == Head) {
      auto ear = g.Save();
      pivot(181, 101, f.flick * 2.6f + f.roll * .4f);
      shape({O, 111, 69, 27, 27}, (l.fur == 0x98634f ? 0xc08b70 : mix(l.fur, white, 18)), 2.6,
            mix(l.fur, ink, 39), l.fur, 255);
      shape({O, 111, 70, 18, 18}, l.ear, 0, 0x22202b, none, 255);
      shape({O, 255, 64, 27, 27}, (l.fur == 0x98634f ? 0xc08b70 : mix(l.fur, white, 18)), 2.6,
            mix(l.fur, ink, 39), l.fur, 255);
      shape({O, 255, 65, 18, 18}, l.ear, 0, 0x22202b, none, 255);
      g.Restore(ear);
      shape({M,   87, 132, C,   93,  82,  139, 57,  182, 59,  C,   232, 57,  270, 86,  279,
             129, C,  289, 174, 250, 205, 184, 207, C,   119, 207, 77,  177, 87,  132, Z},
            (l.fur == 0x98634f ? 0xc08b70 : mix(l.fur, white, 18)), 2.7, mix(l.fur, ink, 39), l.fur,
            255);
      auto crop = g.Save();
      mask({M,   87, 132, C,   93,  82,  139, 57,  182, 59,  C,   232, 57,  270, 86,  279,
            129, C,  289, 174, 250, 205, 184, 207, C,   119, 207, 77,  177, 87,  132, Z});
      shape({O, 181, 173, 37, 27}, l.mark, 0, 0x22202b, none, 255);
      coatDetail(l);
      g.Restore(crop);
      luminousEye(l, f, 136, 133, -1);
      luminousEye(l, f, 224, 133, 1);
      shape({M, 173, 158, Q, 181, 153, 189, 158, Q, 192, 161, 182, 167, Q, 173, 165, 173, 158, Z},
            tone(l.nose, 0x332633), 0, 0x22202b, none, 255);
      smile(f, 182, 167, 0x48303c);
    } else if (part == Torso) {
      shape({M,   130, 196, Q,   179, 181, 231, 196, Q,  265, 220, 270, 268, Q,   269, 288,
             239, 292, L,   124, 291, Q,   93,  287, 96, 265, Q,   99,  222, 130, 196, Z},
            (body == 0x98634f ? 0xa7755d : mix(body, white, 18)), 2.4, mix(body, ink, 39), body, 255);
      shape({O, 125, 274, 24, 17},
            (tone(l.feet, body) == 0x98634f ? 0xa7755d : mix(tone(l.feet, body), white, 18)), 1.7,
            mix(tone(l.feet, body), ink, 39), tone(l.feet, body), 255);
      shape({O, 238, 274, 24, 17},
            (tone(l.feet, body) == 0x98634f ? 0xa7755d : mix(tone(l.feet, body), white, 18)), 1.7,
            mix(tone(l.feet, body), ink, 39), tone(l.feet, body), 255);
    } else if (part == Mantle) {
      shape({M,   128, 190, Q,   180, 211, 234, 190, Q,   263, 214, 282, 244, Q,   291, 257, 269,
             264, Q,   235, 279, 206, 240, Q,   194, 225, 182, 220, Q,   168, 225, 155, 245, Q,
             128, 278, 94,  264, Q,   77,  259, 84,  245, Q,   101, 217, 128, 190, Z},
            0xd2997d, 2, 0xa36d53, 0xad705c, 255);
      shape({M,   89, 250, Q,   116, 275, 145, 245, Q,   166, 224, 181,
             212, Q,  200, 225, 218, 246, Q,   249, 272, 278, 250},
            none, 6, 0xf0c39c, none, 255);
      shape({M, 125, 199, Q, 182, 233, 238, 199}, none, 3.2, 0xf0c39c, none, 255);
      shape({M, 99, 243, Q, 117, 223, 135, 216, M, 229, 216, Q, 251, 229, 266, 246}, none, 1.2,
            0xffffff, none, 40);
      shape({M, 128, 187, Q,   181, 207, 235, 185, L,   249, 206,
             Q, 225, 231, 182, 233, Q,   139, 230, 117, 208, Z},
            0xbc846c, 2.5, 0xf0c39c, none, 255);
      shape({M, 185, 229, L, 183, 269, Q, 200, 277, 215, 269, L, 212, 224, Z}, 0xad735e, 2, 0xf0c39c,
            none, 255);
      shape({M,   119, 202, Q,   180, 226, 243, 201, M,   125, 193, Q,   181, 216, 236, 192, M, 139,
             198, L,   135, 217, M,   157, 205, L,   154, 226, M,   176, 210, L,   175, 230, M, 196,
             210, L,   198, 230, M,   217, 205, L,   221, 223, M,   191, 234, L,   190, 268, M, 205,
             231, L,   207, 271, M,   184, 247, L,   212, 247, M,   184, 260, L,   214, 261},
            none, 2.2, 0xefbe96, none, 255);
    } else if (part == Tail) {
    }
    break;
  }
  case 7: { // Koala
    if (part == Head) {
      auto ear = g.Save();
      pivot(181, 101, f.flick * 2.6f + f.roll * .4f);
      shape({M,   63,  64,  Q, 46,  48,  72,  31,  Q, 97,  15,  110, 35,  Q, 136,
             26,  147, 51,  Q, 166, 69,  151, 86,  Q, 159, 109, 135, 124, Q, 114,
             146, 96,  131, Q, 65,  137, 58,  110, Q, 41,  89,  63,  64,  Z},
            (l.fur == 0x94899f ? 0xb7adbe : mix(l.fur, white, 18)), 2.7, mix(l.fur, ink, 39), l.fur,
            255);
      shape({O, 102, 83, 28, 31}, l.ear, 0, 0x22202b, none, 255);
      shape({M,   221, 64,  Q, 204, 48,  230, 31,  Q, 255, 15,  268, 35,  Q, 294,
             26,  305, 51,  Q, 324, 69,  309, 86,  Q, 317, 109, 293, 124, Q, 272,
             146, 254, 131, Q, 223, 137, 216, 110, Q, 199, 89,  221, 64,  Z},
            (l.fur == 0x94899f ? 0xb7adbe : mix(l.fur, white, 18)), 2.7, mix(l.fur, ink, 39), l.fur,
            255);
      shape({O, 260, 83, 28, 31}, l.ear, 0, 0x22202b, none, 255);
      g.Restore(ear);
      shape({M,   90, 135, C,   91,  82,  130, 62,  181, 62,  C,   232, 62,  271, 92,  273,
             139, C,  273, 184, 235, 208, 182, 208, C,   125, 209, 88,  184, 90,  135, Z},
            (l.fur == 0x94899f ? 0xb7adbe : mix(l.fur, white, 18)), 2.7, mix(l.fur, ink, 39), l.fur,
            255);
      auto crop = g.Save();
      mask({M,   90, 135, C,   91,  82,  130, 62,  181, 62,  C,   232, 62,  271, 92,  273,
            139, C,  273, 184, 235, 208, 182, 208, C,   125, 209, 88,  184, 90,  135, Z});
      shape({O, 181, 180, 33, 25}, l.mark, 0, 0x22202b, none, 127);
      coatDetail(l);
      g.Restore(crop);
      luminousEye(l, f, 138, 137, -1);
      luminousEye(l, f, 225, 137, 1);
      {
        auto transform = g.Save();
        pivot(182, 150, -5);
        shape({O, 182, 150, 14, 19}, tone(l.nose, 0x332c3d), 0, 0x22202b, none, 255);
        g.Restore(transform);
      }
      shape({O, 177, 143, 3, 7}, 0x6e5c70, 0, 0x22202b, none, 153);
      smile(f, 182, 167, 0x48303c);
    } else if (part == Torso) {
      shape({M,   130, 196, Q,   179, 181, 231, 196, Q,  265, 220, 270, 268, Q,   269, 288,
             239, 292, L,   124, 291, Q,   93,  287, 96, 265, Q,   99,  222, 130, 196, Z},
            (body == 0x94899f ? 0xa79db2 : mix(body, white, 18)), 2.4, mix(body, ink, 39), body, 255);
      shape({O, 125, 274, 24, 17},
            (tone(l.feet, body) == 0x94899f ? 0xa79db2 : mix(tone(l.feet, body), white, 18)), 1.7,
            mix(tone(l.feet, body), ink, 39), tone(l.feet, body), 255);
      shape({O, 238, 274, 24, 17},
            (tone(l.feet, body) == 0x94899f ? 0xa79db2 : mix(tone(l.feet, body), white, 18)), 1.7,
            mix(tone(l.feet, body), ink, 39), tone(l.feet, body), 255);
    } else if (part == Mantle) {
      shape({M,   128, 190, Q,   180, 211, 234, 190, Q,   263, 214, 282, 244, Q,   291, 257, 269,
             264, Q,   235, 279, 206, 240, Q,   194, 225, 182, 220, Q,   168, 225, 155, 245, Q,
             128, 278, 94,  264, Q,   77,  259, 84,  245, Q,   101, 217, 128, 190, Z},
            0x9dc1d7, 2, 0x74687e, 0x7398b7, 255);
      shape({M,   89, 250, Q,   116, 275, 145, 245, Q,   166, 224, 181,
             212, Q,  200, 225, 218, 246, Q,   249, 272, 278, 250},
            none, 6, 0xf4e0bb, none, 255);
      shape({M, 125, 199, Q, 182, 233, 238, 199}, none, 3.2, 0xf4e0bb, none, 255);
      shape({M, 99, 243, Q, 117, 223, 135, 216, M, 229, 216, Q, 251, 229, 266, 246}, none, 1.2,
            0xffffff, none, 40);
      shape({M, 125, 191, Q, 181, 210, 238, 190, L, 244, 203, Q, 182, 231, 120, 203, Z}, 0x9dc1d7, 2.4,
            0xf4e0bb, 0x7398b7, 255);
      {
        auto transform = g.Save();
        pivot(218, 219, 0);
        shape({O, 218, 211, 5.2f, 10}, 0x8f9a5b, 1.3, 0xd7d5a1, none, 255);
        g.Restore(transform);
      }
      {
        auto transform = g.Save();
        pivot(218, 219, 90);
        shape({O, 218, 211, 5.2f, 10}, 0x8f9a5b, 1.3, 0xd7d5a1, none, 255);
        g.Restore(transform);
      }
      {
        auto transform = g.Save();
        pivot(218, 219, 180);
        shape({O, 218, 211, 5.2f, 10}, 0x8f9a5b, 1.3, 0xd7d5a1, none, 255);
        g.Restore(transform);
      }
      {
        auto transform = g.Save();
        pivot(218, 219, 270);
        shape({O, 218, 211, 5.2f, 10}, 0x8f9a5b, 1.3, 0xd7d5a1, none, 255);
        g.Restore(transform);
      }
      shape({M, 218, 222, Q, 213, 237, 209, 242}, none, 3, 0xb7bd7b, none, 255);
      shape({M,   121, 232, Q,   123, 240, 131, 242, Q,   123, 244, 121,
             252, Q,   119, 244, 111, 242, Q,   119, 240, 121, 232, Z},
            0xf4e0bb, 0, 0x22202b, none, 255);
    } else if (part == Tail) {
    }
    break;
  }
  case 8: { // Tiger
    if (part == Head) {
      auto ear = g.Save();
      pivot(181, 101, f.flick * 2.6f + f.roll * .4f);
      shape({O, 111, 69, 27, 27}, (l.fur == 0xee8e3d ? 0xffbb74 : mix(l.fur, white, 18)), 2.6,
            mix(l.fur, ink, 39), l.fur, 255);
      shape({O, 111, 70, 18, 18}, l.ear, 0, 0x22202b, none, 255);
      shape({O, 255, 64, 27, 27}, (l.fur == 0xee8e3d ? 0xffbb74 : mix(l.fur, white, 18)), 2.6,
            mix(l.fur, ink, 39), l.fur, 255);
      shape({O, 255, 65, 18, 18}, l.ear, 0, 0x22202b, none, 255);
      g.Restore(ear);
      shape({M,   88, 132, C,   90,  86,  129, 59,  181, 58,  C,   236, 58,  270, 84,  276,
             128, C,  285, 176, 242, 203, 180, 207, C,   119, 207, 80,  175, 88,  132, Z},
            (l.fur == 0xee8e3d ? 0xffbb74 : mix(l.fur, white, 18)), 2.7, mix(l.fur, ink, 39), l.fur,
            255);
      auto crop = g.Save();
      mask({M,   88, 132, C,   90,  86,  129, 59,  181, 58,  C,   236, 58,  270, 84,  276,
            128, C,  285, 176, 242, 203, 180, 207, C,   119, 207, 80,  175, 88,  132, Z});
      shape({M,   78,  167, Q, 123, 175, 150, 158, Q, 178, 151, 181, 166, Q,   199,
             151, 222, 159, Q, 249, 173, 284, 163, L, 283, 215, L,   78,  215, Z},
            0xfff1da, 0, 0x22202b, none, 255);
      shape({M, 142, 57, Q, 145, 83, 154, 90, Q, 164, 91, 159, 57, Z}, l.mark, 0, 0x22202b, none, 255);
      shape({M, 171, 54, L, 176, 87, Q, 182, 99, 189, 88, L, 193, 54, Z}, l.mark, 0, 0x22202b, none,
            255);
      shape({M, 207, 56, Q, 199, 88, 207, 89, Q, 216, 87, 225, 57, Z}, l.mark, 0, 0x22202b, none, 255);
      shape({M, 88, 102, Q, 114, 112, 115, 117, Q, 113, 127, 86, 119, Z}, l.mark, 0, 0x22202b, none,
            255);
      shape({M, 86, 128, Q, 113, 132, 109, 140, Q, 104, 146, 84, 144, Z}, l.mark, 0, 0x22202b, none,
            255);
      shape({M, 86, 153, Q, 107, 151, 112, 157, Q, 115, 165, 88, 170, Z}, l.mark, 0, 0x22202b, none,
            255);
      shape({M, 276, 103, Q, 250, 113, 248, 119, Q, 252, 127, 279, 120, Z}, l.mark, 0, 0x22202b, none,
            255);
      shape({M, 279, 128, Q, 251, 132, 255, 142, L, 281, 144, Z}, l.mark, 0, 0x22202b, none, 255);
      shape({M, 281, 152, Q, 256, 152, 254, 160, Q, 256, 169, 279, 169, Z}, l.mark, 0, 0x22202b, none,
            255);
      coatDetail(l);
      g.Restore(crop);
      luminousEye(l, f, 137, 133, -1);
      luminousEye(l, f, 226, 133, 1);
      shape({M, 173, 158, Q, 181, 153, 189, 158, Q, 192, 161, 182, 167, Q, 173, 165, 173, 158, Z},
            tone(l.nose, 0x332633), 0, 0x22202b, none, 255);
      smile(f, 182, 167, 0x48303c);
    } else if (part == Torso) {
      shape({M,   130, 196, Q,   179, 181, 231, 196, Q,  265, 220, 270, 268, Q,   269, 288,
             239, 292, L,   124, 291, Q,   93,  287, 96, 265, Q,   99,  222, 130, 196, Z},
            (body == 0xee8e3d ? 0xeda45c : mix(body, white, 18)), 2.4, mix(body, ink, 39), body, 255);
      shape({O, 125, 274, 24, 17},
            (tone(l.feet, body) == 0xee8e3d ? 0xeda45c : mix(tone(l.feet, body), white, 18)), 1.7,
            mix(tone(l.feet, body), ink, 39), tone(l.feet, body), 255);
      shape({O, 238, 274, 24, 17},
            (tone(l.feet, body) == 0xee8e3d ? 0xeda45c : mix(tone(l.feet, body), white, 18)), 1.7,
            mix(tone(l.feet, body), ink, 39), tone(l.feet, body), 255);
    } else if (part == Mantle) {
      shape({M,   128, 190, Q,   180, 211, 234, 190, Q,   263, 214, 282, 244, Q,   291, 257, 269,
             264, Q,   235, 279, 206, 240, Q,   194, 225, 182, 220, Q,   168, 225, 155, 245, Q,
             128, 278, 94,  264, Q,   77,  259, 84,  245, Q,   101, 217, 128, 190, Z},
            0x9ba487, 2, 0x925736, 0x778768, 255);
      shape({M,   89, 250, Q,   116, 275, 145, 245, Q,   166, 224, 181,
             212, Q,  200, 225, 218, 246, Q,   249, 272, 278, 250},
            none, 6, 0xf4deb1, none, 255);
      shape({M, 125, 199, Q, 182, 233, 238, 199}, none, 3.2, 0xf4deb1, none, 255);
      shape({M, 99, 243, Q, 117, 223, 135, 216, M, 229, 216, Q, 251, 229, 266, 246}, none, 1.2,
            0xffffff, none, 40);
      shape({M, 125, 191, Q, 181, 210, 238, 190, L, 244, 203, Q, 182, 231, 120, 203, Z}, 0x9ba487, 2.4,
            0xf4deb1, 0x778768, 255);
      shape({M,   119, 227, Q,   121, 235, 129, 237, Q,   121, 239, 119,
             247, Q,   117, 239, 109, 237, Q,   117, 235, 119, 227, Z},
            0xf4deb1, 0, 0x22202b, none, 255);
      {
        auto transform = g.Save();
        g.TranslateTransform(230, 233);
        g.ScaleTransform(0.9, 0.9);
        shape({O, 0, 4, 9, 7}, 0xf4deb1, 0, 0x22202b, none, 255);
        shape({O, -10, -5, 4, 5}, 0xf4deb1, 0, 0x22202b, none, 255);
        shape({O, -3, -10, 4, 5}, 0xf4deb1, 0, 0x22202b, none, 255);
        shape({O, 5, -10, 4, 5}, 0xf4deb1, 0, 0x22202b, none, 255);
        shape({O, 12, -5, 4, 5}, 0xf4deb1, 0, 0x22202b, none, 255);
        g.Restore(transform);
      }
    } else if (part == Tail) {
      shape({M,   260, 267, Q,   285, 251, 286, 226, Q,   286, 187, 307, 184, Q,   334, 177, 340,
             190, Q,   345, 203, 331, 207, Q,   300, 195, 303, 233, Q,   305, 266, 278, 278, Z},
            (tail == 0xee8e3d ? 0xffbb74 : mix(tail, white, 18)), 2.2, mix(tail, ink, 39), tail, 255);
      auto crop = g.Save();
      mask({M,   260, 267, Q,   285, 251, 286, 226, Q,   286, 187, 307, 184, Q,   334, 177, 340,
            190, Q,   345, 203, 331, 207, Q,   300, 195, 303, 233, Q,   305, 266, 278, 278, Z});
      shape({M, 304, 178, L, 317, 210, L, 328, 210, L, 321, 177, Z}, l.mark, 0, 0x22202b, none, 255);
      shape({M, 278, 211, L, 305, 228, L, 310, 239, L, 278, 229, Z}, l.mark, 0, 0x22202b, none, 255);
      shape({M, 278, 247, L, 303, 260, L, 298, 270, L, 270, 258, Z}, l.mark, 0, 0x22202b, none, 255);
      shape({O, 337, 193, 10, 15}, l.mark, 0, 0x22202b, none, 255);
      g.Restore(crop);
    }
    break;
  }
  }
}