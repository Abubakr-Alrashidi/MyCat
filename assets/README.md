# Character artwork

The designs in this folder are not the author's work. All rights to them belong to their respective owners, and the author claims none of those rights.

The application embeds all required resources at build time. It does not contact an art service or need access to the original reference folders at runtime.

- Orbit uses the face from the supplied cat photograph in orbit.png. The reconstructed fur in clean-fur.png fills the regions obscured by the planetary artwork. The renderer combines the layers and the original file remains unchanged.
- Doro uses the supplied full-body illustration in doro.png. The live renderer separates the two front legs on both Doro and Orbit, fills the torso behind them, and keeps the original paw textures on the moving limbs.
- Professor uses the supplied photograph in professor.png. The renderer follows the rounded body contour and excludes both fixed flippers.
- Kyaru and Rin use the supplied cropped character art in kyaru.png and rin.jpg. The renderer adds a matching body and sleeves below each portrait. Rin is a local display name.
- Pilot uses pilot.png from the supplied Seal_Original.svg, with the sample keyboard excluded by the renderer.
- The animal paths in illustrations.hpp are adapted from the supplied dog.svg, fox.svg, rabbit.svg, bear.svg, koala.svg and tiger.svg. Clothing and interactive input devices are drawn separately.

The MIT notice covers the application code. The artwork and character designs are from separate sources. No clearance for commercial use or redistribution of the supplied art has been verified.
