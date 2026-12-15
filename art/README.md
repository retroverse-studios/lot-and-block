# Art: Lot & Block

The painting at the top of the web page. Made with a generative image model
run on the author's own machine: limn, through SwarmUI, with the SDXL model
`juggernautXL_v9`. The model cannot spell, so the prompt asks for no
lettering and all type is set afterwards. The method is Wake Diver's.

    STYLE="1981 vintage video game box art, epic airbrushed painting, rich saturated gouache and airbrush, 1980s illustration, no text"
    NEG="text, letters, numbers, words, typography, logo, watermark, signature, frame, border, photo, 3d render, anime, cartoon, blurry, people faces close up"
    limn -m juggernautXL_v9 -s 1344x768 --seed SEED --negative "$NEG" -o hero-SEED.png "$STYLE, a small new town laid out in a tidy square grid of lots on a green plain beside a river, seen from high above at an angle, straight roads crossing at right angles, little red-roofed houses, a row of shops, a brick factory with a chimney, a power station with lines on poles, empty lots marked out with wooden pegs and string, a brass surveyor's instrument on a tripod on a hill in the foreground, golden evening light, long shadows, distant hills"

| File | Size | Seed | Notes |
| --- | --- | --- | --- |
| `hero.png` | 1344x768 | 23 | A brick village by a river with a crossroads, power lines and a works. The roads are not a grid, and there is no surveyor's instrument or pegged lots |

| `box.png` | 896x1152 | 7 | The box and the label. Same style line and negative; the prompt is below. A brick street with a car, tall chimneys, a power station's towers on the hill and a big orange sky. No grid and no pegged lots |

    a small new town seen from high above at an angle, laid out in a tidy square grid of streets on a green plain beside a winding river, straight roads crossing at right angles, little red-roofed houses in neat rows, a row of shops, a brick factory with a tall chimney, a power station with power lines on poles, empty square lots marked out with wooden pegs, the town in the lower half and a big golden evening sky with tall clouds above, long shadows, distant hills

Seeds 23, 41 and 58 were tried for the box and not kept. `tools/compose_print.py` sets the type and makes the box, the labels and their PDFs in `site/print/`.

Seed 11 was also tried and not kept: a wider valley with tall chimneys and no crossroads.

`site/assets/hero.jpg` is the same picture saved as a JPEG.

Michael has not yet said whether he likes this picture. It is a first try for the "coming soon" page.

## The colours

The web page's colours are a surveyor's sheet: cream paper, blue-black ink, roof red and field green. They are set in the style sheet in `site/index.html` and are not yet agreed.

Under CC BY-NC-SA 4.0 with the docs: `LICENSE-DOCS`.
