# Générateur des sprites pixel art isométriques de Rogue Bike (tuiles 32x16).
# Produit des PNG transparents dans assets/sprites/ : sol (asphalte, pavés), trottoir,
# plaque d'égout (départ), bouche de métro (arrivée), 3 variantes d'immeubles et les personnages
# (6 personnages jouables, voyou en trottinette, voyou en rollers, joggeur civil, 4 boss : cycliste, policier, mamie, voiture),
# ainsi que les effets des attaques
# (fichiers fx_*.png : impact, ondes, entaille, choc, cocktail, flamme, particules). Usage : python tools/GenerateSprites.py
# Dépendance : Pillow (pip install pillow). Les PNG générés sont versionnés : ce script
# ne sert qu'à les régénérer ou les modifier.
import math
import random
from pathlib import Path

from PIL import Image, ImageDraw

TILE_WIDTH = 32          # Largeur d'une tuile en pixels
TILE_HEIGHT = 16         # Hauteur d'une tuile en pixels
HALF_W = TILE_WIDTH / 2
HALF_H = TILE_HEIGHT / 2
BUILDING_HEIGHT = 32     # Hauteur des façades d'immeuble
CURB_HEIGHT = 4          # Hauteur de la bordure de trottoir
OUTPUT_DIR = Path(__file__).resolve().parent.parent / "assets" / "sprites"


def diamond_distance(x, y, center_y):
    """Distance normalisée du centre du pixel (x, y) au centre du losange (1 = bord)."""
    return abs(x + 0.5 - HALF_W) / HALF_W + abs(y + 0.5 - center_y) / HALF_H


def iso_coords(x, y, center_y):
    """Coordonnées (a, b) dans le repère de la tuile, chacune dans [0, 1] à l'intérieur du losange."""
    dx = (x + 0.5 - HALF_W) / HALF_W
    dy = (y + 0.5 - center_y) / HALF_H
    return (dx + dy) / 2 + 0.5, (dy - dx) / 2 + 0.5


def shade(color, amount):
    """Éclaircit (amount > 0) ou assombrit (amount < 0) une couleur RGB, bornée à [0, 255]."""
    return tuple(max(0, min(255, c + amount)) for c in color)


def face_at(x, y, top_center_y, height):
    """Renvoie ('left'|'right', u, v) si le pixel est sur une face verticale, sinon None.
    u : position horizontale sur la face (0..16) ; v : hauteur sous l'arête du dessus (0..height)."""
    cx, cy = x + 0.5, y + 0.5
    if cx < HALF_W:
        edge = top_center_y + cx / 2
        side, u = "left", cx
    else:
        edge = top_center_y + HALF_H - (cx - HALF_W) / 2
        side, u = "right", cx - HALF_W
    v = cy - edge
    return (side, u, v) if 0 <= v <= height else None


def fill_floor(image, center_y, texture):
    """Remplit le losange de centre vertical center_y avec texture(x, y) -> couleur RGB."""
    for y in range(image.height):
        for x in range(image.width):
            if diamond_distance(x, y, center_y) <= 1.0:
                image.putpixel((x, y), texture(x, y) + (255,))


def asphalt_texture(rng):
    """Asphalte gris foncé grainé."""
    base = (58, 58, 63)
    return lambda x, y: shade(base, rng.choice((-8, -4, 0, 0, 0, 4, 9)))


def pavement_texture(rng, center_y):
    """Pavés beiges 4x4 par tuile, joints sombres, légère variation par pavé."""
    stone_shades = {}

    def texture(x, y):
        a, b = iso_coords(x, y, center_y)
        if (a * 4) % 1 < 0.14 or (b * 4) % 1 < 0.14:
            return (92, 84, 76)
        stone = (int(a * 4), int(b * 4))
        stone_shades.setdefault(stone, rng.choice((-10, -5, 0, 5, 8)))
        return shade((132, 121, 106), stone_shades[stone] + rng.choice((-3, 0, 0, 3)))

    return texture


def make_floor(name, texture_factory):
    """Crée un sprite de sol 32x16."""
    image = Image.new("RGBA", (TILE_WIDTH, TILE_HEIGHT), (0, 0, 0, 0))
    fill_floor(image, HALF_H, texture_factory)
    image.save(OUTPUT_DIR / name)


def make_sidewalk():
    """Trottoir gris : dalle claire avec joints, bordure de CURB_HEIGHT pixels."""
    rng = random.Random(3)
    image = Image.new("RGBA", (TILE_WIDTH, TILE_HEIGHT + CURB_HEIGHT), (0, 0, 0, 0))
    for y in range(image.height):
        for x in range(image.width):
            face = face_at(x, y, HALF_H, CURB_HEIGHT)
            if face:
                color = (126, 126, 122) if face[0] == "left" else (98, 98, 95)
                image.putpixel((x, y), color + (255,))

    def slab(x, y):
        a, b = iso_coords(x, y, HALF_H)
        if (a * 2) % 1 < 0.08 or (b * 2) % 1 < 0.08:
            return (128, 128, 124)
        return shade((168, 168, 163), rng.choice((-4, 0, 0, 3)))

    fill_floor(image, HALF_H, slab)
    image.save(OUTPUT_DIR / "sidewalk.png")


def make_building(name, wall_color, pattern, seed):
    """Immeuble : toit plat avec rebord, deux façades à fenêtres (gauche éclairée, droite à l'ombre)."""
    rng = random.Random(seed)
    image = Image.new("RGBA", (TILE_WIDTH, TILE_HEIGHT + BUILDING_HEIGHT), (0, 0, 0, 0))
    lit_windows = {}
    for y in range(image.height):
        for x in range(image.width):
            face = face_at(x, y, HALF_H, BUILDING_HEIGHT)
            if not face:
                continue
            side, u, v = face
            color = wall_color if side == "left" else shade(wall_color, -28)
            # Motif du matériau (briques, panneaux de béton, crépi)
            if pattern == "brick" and int(v) % 3 == 0:
                color = shade(color, -18)
            elif pattern == "concrete" and int(v) % 10 == 0:
                color = shade(color, -14)
            else:
                color = shade(color, rng.choice((-3, 0, 0, 3)))
            # Fenêtres : 3 colonnes par façade, une rangée par étage
            column, row = int(u // 5.4), int(v // 10)
            if 1.2 <= u % 5.4 <= 3.6 and 3 <= v % 10 <= 7 and v < BUILDING_HEIGHT - 2:
                lit = lit_windows.setdefault((side, column, row), rng.random() < 0.35)
                color = (236, 204, 110) if lit else (44, 58, 84)
                if side == "right":
                    color = shade(color, -25)
            # Arête verticale avant et bas de façade
            if abs(x + 0.5 - HALF_W) < 1.0 or v > BUILDING_HEIGHT - 1.5:
                color = shade(color, -35)
            image.putpixel((x, y), color + (255,))

    def roof(x, y):
        distance = diamond_distance(x, y, HALF_H)
        return (150, 146, 140) if distance > 0.78 else shade((84, 82, 80), rng.choice((-3, 0, 3)))

    fill_floor(image, HALF_H, roof)
    image.save(OUTPUT_DIR / name)


def make_manhole():
    """Plaque d'égout (case de départ) : dalle pavée avec une plaque ronde en fonte quadrillée."""
    rng = random.Random(7)
    image = Image.new("RGBA", (TILE_WIDTH, TILE_HEIGHT), (0, 0, 0, 0))
    pavement = pavement_texture(rng, HALF_H)
    radius_x, radius_y = 8.0, 4.0   # cercle vu en isométrique : ellipse 2:1

    def tile(x, y):
        dx = (x + 0.5 - HALF_W) / radius_x
        dy = (y + 0.5 - HALF_H) / radius_y
        distance = dx * dx + dy * dy
        if distance > 1.0:
            return pavement(x, y)
        if distance > 0.62:
            return (46, 46, 50)            # cerclage
        a, b = iso_coords(x, y, HALF_H)
        if (a * 8) % 1 < 0.3 or (b * 8) % 1 < 0.3:
            return (58, 58, 63)            # rainures du quadrillage
        return (88, 88, 94)                # fonte

    fill_floor(image, HALF_H, tile)
    image.save(OUTPUT_DIR / "manhole.png")


M_LETTER = ["1...1", "11.11", "1.1.1", "1...1", "1...1"]


def make_metro():
    """Bouche de métro : dalle pavée, trémie avec marches, rambarde et panneau « M »."""
    rng = random.Random(5)
    image = Image.new("RGBA", (TILE_WIDTH, TILE_WIDTH), (0, 0, 0, 0))
    base_center_y = TILE_WIDTH - HALF_H
    pavement = pavement_texture(rng, base_center_y)

    def tile(x, y):
        a, b = iso_coords(x, y, base_center_y)
        if 0.22 <= a <= 0.78 and 0.22 <= b <= 0.78:
            if a < 0.27 or b < 0.27:
                return (190, 190, 186)          # rambarde
            step = int((a - 0.22) / 0.56 * 6)
            return (36, 36, 42) if step % 2 else (68, 68, 76)  # marches qui descendent
        return pavement(x, y)

    fill_floor(image, base_center_y, tile)
    # Poteau et panneau
    for y in range(7, 21):
        for x in (6, 7):
            image.putpixel((x, y), (60, 60, 64, 255))
    for y in range(1, 9):
        for x in range(2, 12):
            image.putpixel((x, y), (32, 120, 72, 255))
    for row, line in enumerate(M_LETTER):
        for column, pixel in enumerate(line):
            if pixel == "1":
                image.putpixel((4 + column, 2 + row), (250, 250, 245, 255))
    image.save(OUTPUT_DIR / "metro.png")


# ----- Personnages (vus de profil, tournés vers la droite) -----

# Palette commune des personnages
CHARACTER_COLORS = {
    "k": (18, 18, 22),       # contour
    "f": (226, 180, 140),    # peau
    "e": (40, 30, 30),       # yeux
    "v": (50, 80, 120),      # visière
    "V": (170, 210, 240),    # reflet de visière
    "p": (52, 62, 96),       # jean
    "g": (30, 28, 30),       # gants, chaussures
    "m": (140, 140, 150),    # métal
    "w": (35, 35, 40),       # roues
    "W": (200, 200, 60),     # roues de rollers
}

# Motard à pied : casque intégral rouge, blouson noir
PLAYER = [
    "......kkkkk.....",
    ".....khhhhhk....",
    "....khhhhhhVk...",
    "....khhhhvvvk...",
    "....kHhhhvvvk...",
    "....kHHhhhhHk...",
    ".....kkHHHHk....",
    "....kjjjjjjjk...",
    "...kjjjjjjjjjk..",
    "...kjJjjjjjJjk..",
    "...kjJjjjjjJjk..",
    "...kgJjjjjjJgk..",
    "....kJjjjjjJk...",
    ".....kpppppk....",
    ".....kpppppk....",
    ".....kpp.ppk....",
    ".....kpp.ppk....",
    ".....kpp.ppk....",
    "....kggg.gggk...",
    "....kkkk.kkkk...",
]
PLAYER_COLORS = {"h": (210, 40, 40), "H": (140, 20, 25), "j": (34, 34, 40), "J": (18, 18, 22)}

# Voyou rapide : sweat à capuche vert, trottinette
FAST_ENEMY = [
    ".....kkkkk..........",
    "....kcccccck........",
    "....kccfffck........",
    "....kcffeffk........",
    "....kcfffffk...kkk..",
    ".....kccccck..kmmmk.",
    "....kcccccccckkkmk..",
    "...kcCcccccccffkmk..",
    "...kcCcccccCk.kkmk..",
    "....kCcccccCk...kmk.",
    ".....kpppppk....kmk.",
    ".....kpp.ppk....kmk.",
    ".....kpp.ppk....kmk.",
    ".....kpp.ppk....kmk.",
    "....kggg.gggk...kmk.",
    "..kmmmmmmmmmmmmmmmk.",
    ".kwwk..........kwwk.",
    "..kk............kk..",
]
FAST_COLORS = {"c": (60, 150, 80), "C": (35, 100, 55)}

# Voyou costaud : bonnet, blouson large bordeaux, rollers
HEAVY_ENEMY = [
    "......kkkkkk......",
    ".....kbbbbbbk.....",
    ".....kbBbbBbk.....",
    ".....kffffffk.....",
    ".....kffeffek.....",
    ".....kffffffk.....",
    "....kkjjjjjjkk....",
    "..kkjjjjjjjjjjkk..",
    ".kjjjjjjjjjjjjjjk.",
    ".kjjJjjjjjjjjJjjk.",
    ".kjjJjjjjjjjjJjjk.",
    ".kffJjjjjjjjjJffk.",
    "..kkJjjjjjjjjJkk..",
    "....kppppppppk....",
    "....kppp..pppk....",
    "....kppp..pppk....",
    "....kppp..pppk....",
    "...kgggg..ggggk...",
    "...kmmmm..mmmmk...",
    "...kWkWk..kWkWk...",
]
HEAVY_COLORS = {"b": (40, 40, 48), "B": (200, 60, 60), "j": (120, 30, 40), "J": (80, 18, 26)}

# ----- Personnages jouables (en plus du motard) -----

# Membre de gang : bandana rouge, sweat gris, jean
GANG = [
    "......kkkkk.....",
    ".....krrrrrk....",
    "....krrrrrrRk...",
    "....kffffffRR...",
    "....kffffefk....",
    "....kffffffk....",
    ".....kffffk.....",
    "....khhhhhhhk...",
    "...khhhhhhhhhk..",
    "...khHhhhhhHhk..",
    "...khHhHHhhHhk..",
    "...kfHhhhhhHfk..",
    "....kHhhhhhHk...",
    ".....kpppppk....",
    ".....kpp.ppk....",
    ".....kpp.ppk....",
    ".....kpp.ppk....",
    "....kggg.gggk...",
    "....kkkk.kkkk...",
]
GANG_COLORS = {"r": (200, 30, 40), "R": (140, 20, 30), "h": (90, 90, 100), "H": (60, 60, 70)}

# Biker à chopper : bandana noir, lunettes de soleil, barbe, gilet en cuir sur t-shirt blanc, bottes
CHOPPER = [
    "......kkkkkk......",
    ".....kbbbbbbk.....",
    "....kbbbbbbbbk....",
    "....kffffffffk....",
    "....kfsssfsssk....",
    "....kffffffffk....",
    "....kBBffffBBk....",
    "....kBBBBBBBBk....",
    ".....kBBBBBBk.....",
    "...kkllltttlllkk..",
    "..kfllllttlllllfk.",
    "..kfllllttlllllfk.",
    "..kfllllttlllllfk.",
    "..kkllllllllllkk..",
    "....kpppppppppk...",
    "....kppppkppppk...",
    "....kpppk.kpppk...",
    "....kpppk.kpppk...",
    "...kggggk.kggggk..",
    "...kkkkkk.kkkkkk..",
]
CHOPPER_COLORS = {"b": (25, 25, 30), "s": (10, 10, 15), "B": (110, 80, 55), "l": (40, 32, 30), "t": (235, 235, 235)}

# Pilote de cross : casque orange à bande blanche, lunettes jaunes, maillot orange, pantalon blanc, bottes
MOTOCROSS = [
    ".....kkkkkk.....",
    "....koooooook...",
    "...kooxxxxoooo..",
    "...koooooooyyk..",
    "...koooooooyyk..",
    "...kOooooooookk.",
    "....kOOOOOOOk...",
    "....kooxxxxook..",
    "...koooxxxxoook.",
    "...koOoxxxxoOok.",
    "...koOoooooooOk.",
    "...kgOoooooooOgk",
    "....kOoooooooOk.",
    ".....kxxxxxk....",
    ".....kxx.xxk....",
    ".....kxx.xxk....",
    ".....kxx.xxk....",
    "....kggg.gggk...",
    "....kggg.gggk...",
    "....kkkk.kkkk...",
]
MOTOCROSS_COLORS = {"o": (240, 120, 30), "O": (180, 80, 20), "x": (240, 240, 240), "y": (250, 210, 60)}

# Motarde : casque rose, queue de cheval, blouson de cuir noir
FEMALE_BIKER = [
    "......kkkkk.....",
    ".....knnnnnk....",
    "....knnnnnnVk...",
    "...akNnnnvvvk...",
    "..aakNnnnvvvk...",
    "..aa.kNnnnnnk...",
    "..a...kkNNNk....",
    ".....kjjjjjk....",
    "....kjjjjjjjk...",
    "....kjJjjjJjk...",
    "....kjJjjjJjk...",
    "....kgJjjjJgk...",
    ".....kJjjjJk....",
    ".....kpppppk....",
    ".....kpp.ppk....",
    ".....kpp.ppk....",
    ".....kpp.ppk....",
    ".....kgg.ggk....",
    "....kggg.gggk...",
    "....kkkk.kkkk...",
]
FEMALE_BIKER_COLORS = {"n": (240, 110, 170), "N": (180, 70, 120), "a": (110, 60, 35), "j": (30, 28, 34), "J": (15, 15, 18)}

# Livreur en scooter : casque bleu, gros sac de livraison vert dans le dos
DELIVERY_RIDER = [
    "......kkkkk.....",
    ".....kuuuuuk....",
    "....kuuuuuuVk...",
    "....kUuuuvvvk...",
    "....kUuuuvvvk...",
    "kkkkkkUuuuuuk...",
    "kqqqqkkkUUUk....",
    "kqQQqkjjjjjjk...",
    "kqQQqkjjjjjjjk..",
    "kqqqqkjJjjjJjk..",
    "kqqqqkjJjjjJjk..",
    "kkkkkkgJjjjJgk..",
    ".....kJjjjjJk...",
    ".....kpppppk....",
    ".....kpp.ppk....",
    ".....kpp.ppk....",
    ".....kpp.ppk....",
    "....kggg.gggk...",
    "....kkkk.kkkk...",
]
DELIVERY_RIDER_COLORS = {"u": (50, 110, 200), "U": (30, 70, 140), "q": (60, 170, 90), "Q": (240, 240, 240),
                         "j": (70, 80, 90), "J": (45, 50, 60)}

# Civil : joggeur en pleine course, bandeau, débardeur turquoise, short noir, baskets blanches
CIVILIAN = [
    "......kkkk......",
    ".....kffffk.....",
    ".....kbbbbk.....",
    ".....kffefk.....",
    ".....kffffk.....",
    "......kffk......",
    ".....kttttk.....",
    "....kttttttk....",
    "...kftTttTtfk...",
    "..kf.kttttk.fk..",
    "..k..kttttk..k..",
    ".....kssssk.....",
    ".....kss.ssk....",
    "....kff..kffk...",
    "...kff....kffk..",
    "..kff......kfk..",
    ".kgg........kgk.",
    ".kkk........kkk.",
]
CIVILIAN_COLORS = {"b": (240, 240, 245), "t": (40, 190, 190), "T": (20, 130, 135), "s": (30, 30, 36),
                   "g": (235, 235, 240)}

SHADOW_COLOR = (0, 0, 0, 90)


def make_character(name, grid, colors):
    """Personnage dessiné à partir d'une grille de caractères, avec une ombre ovale sous les pieds."""
    width = max(len(row) for row in grid)
    image = Image.new("RGBA", (width, len(grid) + 2), (0, 0, 0, 0))
    ImageDraw.Draw(image).ellipse((1, len(grid) - 2, width - 2, len(grid) + 1), fill=SHADOW_COLOR)
    palette = {**CHARACTER_COLORS, **colors}
    for y, row in enumerate(grid):
        for x, color in enumerate(row):
            if color != ".":
                image.putpixel((x, y), palette[color] + (255,))
    image.save(OUTPUT_DIR / name)


def make_boss():
    """Boss : cycliste en maillot jaune et casque, sur un vélo de course (couvre 2x2 cases)."""
    width, height = 60, 46
    image = Image.new("RGBA", (width, height), (0, 0, 0, 0))
    draw = ImageDraw.Draw(image)
    outline = CHARACTER_COLORS["k"] + (255,)
    frame_color = (30, 110, 200, 255)
    jersey, jersey_dark = (240, 200, 40, 255), (190, 150, 20, 255)
    skin = CHARACTER_COLORS["f"] + (255,)
    rear, front, pedal = (14, 34), (46, 34), (28, 34)
    seat, handle = (23, 20), (41, 18)

    draw.ellipse((4, 40, width - 5, 45), fill=SHADOW_COLOR)
    # Roues : pneu épais, jante, moyeu
    for cx, cy in (rear, front):
        draw.ellipse((cx - 10, cy - 10, cx + 10, cy + 10), outline=outline, width=3)
        draw.ellipse((cx - 7, cy - 7, cx + 7, cy + 7), outline=CHARACTER_COLORS["m"] + (255,), width=1)
        draw.line((cx - 6, cy, cx + 6, cy), fill=CHARACTER_COLORS["m"] + (255,))
        draw.line((cx, cy - 6, cx, cy + 6), fill=CHARACTER_COLORS["m"] + (255,))
        draw.rectangle((cx - 1, cy - 1, cx + 1, cy + 1), fill=outline)
    # Cadre
    for start, end in ((rear, pedal), (pedal, seat), (seat, rear), (pedal, handle), (seat, handle), (handle, front)):
        draw.line((*start, *end), fill=frame_color, width=2)
    draw.line((19, 19, 27, 19), fill=outline, width=2)          # selle
    draw.line((40, 16, 45, 17), fill=outline, width=2)          # guidon
    # Cycliste penché : jambe, buste, bras, tête casquée
    draw.line((24, 20, 31, 28), fill=(30, 30, 36, 255), width=4)   # cuisse (cuissard noir)
    draw.line((31, 28, 28, 35), fill=skin, width=3)                # mollet
    draw.rectangle((26, 35, 31, 36), fill=outline)                 # chaussure
    draw.polygon([(20, 18), (26, 9), (36, 10), (30, 21)], fill=jersey, outline=outline)
    draw.line((27, 15, 33, 12), fill=jersey_dark, width=2)         # bande du maillot
    draw.line((34, 12, 41, 17), fill=skin, width=3)                # bras
    draw.ellipse((33, 2, 43, 11), fill=jersey, outline=outline)    # casque
    draw.line((40, 6, 44, 7), fill=CHARACTER_COLORS["v"] + (255,), width=2)   # lunettes
    image.save(OUTPUT_DIR / "boss.png")


def make_police():
    """Boss policier : grand agent en uniforme bleu, casquette et pistolet tendu (couvre 2x2 cases)."""
    width, height = 40, 48
    image = Image.new("RGBA", (width, height), (0, 0, 0, 0))
    draw = ImageDraw.Draw(image)
    outline = CHARACTER_COLORS["k"] + (255,)
    uniform, uniform_dark = (40, 70, 150, 255), (25, 45, 105, 255)
    skin = CHARACTER_COLORS["f"] + (255,)
    draw.ellipse((6, 42, width - 7, 47), fill=SHADOW_COLOR)
    # Jambes et chaussures
    draw.rectangle((13, 30, 18, 42), fill=uniform_dark, outline=outline)
    draw.rectangle((21, 30, 26, 42), fill=uniform_dark, outline=outline)
    draw.rectangle((12, 42, 19, 44), fill=outline)
    draw.rectangle((20, 42, 27, 44), fill=outline)
    # Buste, ceinture, insigne
    draw.rectangle((11, 15, 28, 31), fill=uniform, outline=outline)
    draw.rectangle((11, 28, 28, 30), fill=(30, 30, 36, 255))
    draw.rectangle((14, 18, 16, 20), fill=(240, 200, 40, 255))
    # Bras tendu et pistolet
    draw.line((27, 18, 36, 18), fill=uniform, width=4)
    draw.rectangle((35, 16, 38, 19), fill=skin)
    draw.rectangle((36, 13, 39, 16), fill=(50, 50, 55, 255))
    draw.line((11, 18, 9, 28), fill=uniform, width=4)
    # Tête et casquette
    draw.ellipse((13, 4, 26, 16), fill=skin, outline=outline)
    draw.rectangle((12, 2, 27, 7), fill=uniform_dark, outline=outline)
    draw.rectangle((12, 7, 30, 8), fill=outline)
    draw.point((22, 11), fill=outline)
    image.save(OUTPUT_DIR / "boss_police.png")


def make_granny():
    """Boss mamie : chignon gris, robe violette, châle, canne levée (couvre 2x2 cases)."""
    width, height = 40, 46
    image = Image.new("RGBA", (width, height), (0, 0, 0, 0))
    draw = ImageDraw.Draw(image)
    outline = CHARACTER_COLORS["k"] + (255,)
    dress, shawl = (130, 60, 150, 255), (200, 170, 120, 255)
    skin = CHARACTER_COLORS["f"] + (255,)
    hair = (205, 205, 210, 255)
    draw.ellipse((6, 40, width - 7, 45), fill=SHADOW_COLOR)
    # Robe évasée et chaussures
    draw.polygon([(13, 18), (26, 18), (30, 40), (9, 40)], fill=dress, outline=outline)
    draw.rectangle((11, 40, 16, 42), fill=outline)
    draw.rectangle((23, 40, 28, 42), fill=outline)
    # Châle
    draw.polygon([(12, 17), (27, 17), (19, 27)], fill=shawl, outline=outline)
    # Canne levée (bois) tenue à droite
    draw.line((27, 22, 37, 6), fill=(120, 75, 35, 255), width=3)
    draw.arc((33, 2, 40, 9), 180, 360, fill=(120, 75, 35, 255), width=2)
    draw.rectangle((25, 20, 28, 23), fill=skin)
    # Tête, lunettes, chignon
    draw.ellipse((13, 5, 26, 17), fill=skin, outline=outline)
    draw.ellipse((15, 0, 24, 7), fill=hair, outline=outline)
    draw.rectangle((15, 10, 18, 12), outline=outline)
    draw.rectangle((21, 10, 24, 12), outline=outline)
    image.save(OUTPUT_DIR / "boss_granny.png")


def make_car():
    """Boss voiture : berline rouge vue de trois quarts, vitres, phares et roues (couvre 2x2 cases)."""
    width, height = 62, 40
    image = Image.new("RGBA", (width, height), (0, 0, 0, 0))
    draw = ImageDraw.Draw(image)
    outline = CHARACTER_COLORS["k"] + (255,)
    body, body_dark = (200, 35, 40, 255), (140, 20, 25, 255)
    glass = (150, 200, 235, 255)
    draw.ellipse((3, 33, width - 4, 39), fill=SHADOW_COLOR)
    # Caisse : bas de caisse, capot, toit
    draw.rectangle((3, 18, 58, 31), fill=body, outline=outline)
    draw.line((4, 28, 57, 28), fill=body_dark, width=2)
    draw.polygon([(14, 18), (20, 6), (42, 6), (49, 18)], fill=body, outline=outline)
    # Vitres
    draw.polygon([(17, 17), (22, 9), (30, 9), (30, 17)], fill=glass, outline=outline)
    draw.polygon([(33, 17), (33, 9), (40, 9), (45, 17)], fill=glass, outline=outline)
    # Phares et feux
    draw.rectangle((55, 20, 58, 23), fill=(255, 240, 150, 255))
    draw.rectangle((3, 20, 5, 23), fill=(255, 90, 60, 255))
    # Roues
    for cx in (15, 47):
        draw.ellipse((cx - 6, 25, cx + 6, 37), fill=outline)
        draw.ellipse((cx - 3, 28, cx + 3, 34), fill=CHARACTER_COLORS["m"] + (255,))
    image.save(OUTPUT_DIR / "boss_car.png")


# ----- Effets des attaques (dessinés centrés, transparents) -----

def new_effect(width, height):
    """Image transparente width x height et son outil de dessin."""
    image = Image.new("RGBA", (width, height), (0, 0, 0, 0))
    return image, ImageDraw.Draw(image)


def star_points(cx, cy, outer, inner, count, flatten=1.0):
    """Sommets d'une étoile à count branches (aplatie verticalement par flatten)."""
    points = []
    for index in range(count * 2):
        radius = outer if index % 2 == 0 else inner
        angle = math.pi * index / count - math.pi / 2
        points.append((cx + radius * math.cos(angle), cy + radius * math.sin(angle) * flatten))
    return points


def make_impact():
    """Coup de casque : étoile d'impact jaune à cœur blanc."""
    image, draw = new_effect(16, 16)
    draw.polygon(star_points(7.5, 7.5, 7.5, 3, 8), fill=(255, 200, 60, 255), outline=(200, 110, 30, 255))
    draw.polygon(star_points(7.5, 7.5, 4, 1.5, 8), fill=(255, 250, 220, 255))
    image.save(OUTPUT_DIR / "fx_impact.png")


def make_ring(name, outer_color, inner_color, width):
    """Onde au sol : ellipse (forme d'une case) au contour épais et à la lisière claire."""
    image, draw = new_effect(32, 16)
    draw.ellipse((0, 0, 31, 15), outline=outer_color, width=width)
    draw.ellipse((width, width, 31 - width, 15 - width), outline=inner_color, width=1)
    image.save(OUTPUT_DIR / name)


def make_slash():
    """Couteau : deux entailles blanches en arc."""
    image, draw = new_effect(16, 16)
    draw.arc((1, 1, 15, 15), 200, 330, fill=(235, 235, 245, 255), width=2)
    draw.arc((4, 4, 14, 14), 210, 320, fill=(190, 200, 220, 255), width=1)
    image.save(OUTPUT_DIR / "fx_slash.png")


def make_smash():
    """Batte : choc au sol aplati, orange et brun."""
    image, draw = new_effect(24, 12)
    draw.polygon(star_points(11.5, 5.5, 11.5, 4, 7, 0.5), fill=(230, 150, 60, 255), outline=(110, 70, 40, 255))
    draw.polygon(star_points(11.5, 5.5, 5, 2, 7, 0.5), fill=(255, 230, 150, 255))
    image.save(OUTPUT_DIR / "fx_smash.png")


def make_bottle():
    """Cocktail : bouteille verte et mèche enflammée."""
    image, draw = new_effect(6, 12)
    draw.rectangle((1, 5, 4, 11), fill=(60, 140, 70, 255), outline=(20, 50, 25, 255))
    draw.rectangle((2, 3, 3, 4), fill=(60, 140, 70, 255))
    draw.point((2, 6), fill=(170, 230, 170, 255))
    draw.rectangle((2, 1, 3, 2), fill=(230, 220, 200, 255))
    draw.point((2, 0), fill=(255, 140, 30, 255))
    draw.point((3, 0), fill=(255, 220, 60, 255))
    image.save(OUTPUT_DIR / "fx_bottle.png")


def make_flame(rng):
    """Flamme au sol : couches rouge, orange et jaune aux bords irréguliers."""
    image, draw = new_effect(16, 20)
    layers = ((7.5, 19, (200, 40, 20, 230)), (5.5, 14, (250, 120, 30, 240)), (3.5, 9, (255, 220, 80, 255)))
    for half_width, height, color in layers:
        top = 19 - height
        points = [(7.5 - half_width, 19), (7.5 - half_width * 0.6, top + height * 0.4),
                  (7.5 + rng.uniform(-1.5, 1.5), top), (7.5 + half_width * 0.6, top + height * 0.5),
                  (7.5 + half_width, 19)]
        draw.polygon(points, fill=color)
    image.save(OUTPUT_DIR / "fx_flame.png")


def make_dot(name, size, color, core_color=None):
    """Petite particule ronde (étincelle, braise, poussière, fumée)."""
    image, draw = new_effect(size, size)
    draw.ellipse((0, 0, size - 1, size - 1), fill=color)
    if core_color is not None and size >= 3:
        draw.point((size // 2, size // 2), fill=core_color)
    image.save(OUTPUT_DIR / name)


def make_swoosh():
    """Sac du livreur : large arc de mouvement blanc."""
    image, draw = new_effect(20, 12)
    draw.arc((0, 0, 19, 22), 200, 340, fill=(245, 245, 250, 230), width=3)
    image.save(OUTPUT_DIR / "fx_swoosh.png")


def make_parcel():
    """Colis lancé : carton marron et ruban."""
    image, draw = new_effect(8, 7)
    draw.rectangle((0, 0, 7, 6), fill=(190, 140, 80, 255), outline=(110, 75, 40, 255))
    draw.line((4, 0, 4, 6), fill=(230, 210, 150, 255))
    image.save(OUTPUT_DIR / "fx_parcel.png")


def make_chain():
    """Chaîne de la motarde : anneau de maillons gris."""
    image, draw = new_effect(28, 14)
    for index in range(12):
        angle = 2 * math.pi * index / 12
        x, y = 14 + 11 * math.cos(angle), 7 + 5 * math.sin(angle)
        draw.ellipse((x - 2, y - 1.5, x + 2, y + 1.5), outline=(190, 190, 200, 255))
    image.save(OUTPUT_DIR / "fx_chain.png")


def make_firecracker():
    """Pétard lancé : bâton rouge et mèche allumée."""
    image, draw = new_effect(4, 9)
    draw.rectangle((0, 3, 3, 8), fill=(210, 40, 40, 255), outline=(120, 20, 20, 255))
    draw.point((1, 2), fill=(230, 220, 200, 255))
    draw.point((2, 1), fill=(255, 220, 60, 255))
    draw.point((1, 0), fill=(255, 140, 30, 255))
    image.save(OUTPUT_DIR / "fx_firecracker.png")


def make_blast():
    """Explosion du pétard : étoile rouge et jaune."""
    image, draw = new_effect(18, 18)
    draw.polygon(star_points(8.5, 8.5, 8.5, 3.5, 10), fill=(230, 60, 40, 255), outline=(140, 30, 20, 255))
    draw.polygon(star_points(8.5, 8.5, 5, 2, 10), fill=(255, 220, 80, 255))
    image.save(OUTPUT_DIR / "fx_blast.png")


def make_mud():
    """Boue du pilote de cross : boulette (projectile) et flaque éclaboussée."""
    image, draw = new_effect(6, 6)
    draw.ellipse((0, 0, 5, 5), fill=(110, 75, 45, 255), outline=(70, 45, 25, 255))
    image.save(OUTPUT_DIR / "fx_mudball.png")
    image, draw = new_effect(26, 12)
    draw.ellipse((3, 3, 22, 11), fill=(105, 70, 40, 220))
    for x, y in ((1, 2), (22, 1), (12, 0), (24, 8)):
        draw.ellipse((x, y, x + 2, y + 2), fill=(105, 70, 40, 220))
    draw.ellipse((8, 5, 14, 8), fill=(140, 100, 60, 220))
    image.save(OUTPUT_DIR / "fx_mud.png")


def make_glass():
    """Bouteille du membre de gang : bouteille brune, puis éclats de verre."""
    image, draw = new_effect(5, 11)
    draw.rectangle((0, 4, 4, 10), fill=(120, 70, 30, 255), outline=(60, 35, 15, 255))
    draw.rectangle((1, 0, 3, 3), fill=(120, 70, 30, 255), outline=(60, 35, 15, 255))
    draw.point((1, 6), fill=(200, 150, 90, 255))
    image.save(OUTPUT_DIR / "fx_glassbottle.png")
    image, draw = new_effect(4, 4)
    draw.polygon([(0, 3), (2, 0), (3, 2)], fill=(190, 230, 245, 255))
    image.save(OUTPUT_DIR / "fx_glass.png")


def make_can():
    """Bidon d'essence du biker : jerrican rouge."""
    image, draw = new_effect(9, 10)
    draw.rectangle((0, 2, 8, 9), fill=(200, 30, 30, 255), outline=(110, 15, 15, 255))
    draw.rectangle((5, 0, 7, 2), fill=(60, 60, 60, 255))
    draw.line((1, 4, 7, 8), fill=(150, 20, 20, 255))
    image.save(OUTPUT_DIR / "fx_can.png")


def make_muzzle():
    """Tir du policier : éclair jaune au bout du canon."""
    image, draw = new_effect(12, 12)
    draw.polygon(star_points(6, 6, 6, 2, 6), fill=(255, 220, 80, 255))
    draw.polygon(star_points(6, 6, 3, 1, 6), fill=(255, 255, 230, 255))
    image.save(OUTPUT_DIR / "fx_muzzle.png")


def make_bullet():
    """Balle du policier : petit trait doré."""
    image, draw = new_effect(6, 4)
    draw.rectangle((0, 1, 5, 2), fill=(230, 190, 60, 255))
    draw.point((5, 1), fill=(255, 250, 220, 255))
    image.save(OUTPUT_DIR / "fx_bullet.png")


def make_cane():
    """Coup de canne : arc de mouvement brun avec le bout de la canne."""
    image, draw = new_effect(20, 14)
    draw.arc((1, 1, 19, 25), 200, 340, fill=(160, 110, 60, 230), width=3)
    draw.arc((4, 4, 16, 22), 210, 330, fill=(240, 220, 190, 160), width=1)
    image.save(OUTPUT_DIR / "fx_cane.png")


def make_heal():
    """Soin de la mamie : croix verte."""
    image, draw = new_effect(11, 11)
    draw.rectangle((4, 0, 6, 10), fill=(70, 210, 90, 255), outline=(30, 120, 45, 255))
    draw.rectangle((0, 4, 10, 6), fill=(70, 210, 90, 255), outline=(30, 120, 45, 255))
    draw.rectangle((5, 1, 5, 9), fill=(180, 250, 190, 255))
    image.save(OUTPUT_DIR / "fx_heal.png")


def make_stars():
    """Voiture étourdie : trois petites étoiles jaunes en couronne."""
    image, draw = new_effect(24, 10)
    for cx in (4, 12, 20):
        draw.polygon(star_points(cx, 5, 4, 1.6, 5), fill=(255, 225, 70, 255), outline=(190, 140, 20, 255))
    image.save(OUTPUT_DIR / "fx_stars.png")


def make_effects():
    """Génère tous les sprites d'effets."""
    make_impact()
    make_ring("fx_ring.png", (150, 210, 255, 255), (235, 250, 255, 255), 2)
    make_ring("fx_shock.png", (255, 140, 40, 255), (255, 225, 130, 255), 3)
    make_slash()
    make_smash()
    make_bottle()
    make_flame(random.Random(21))
    make_dot("fx_spark.png", 3, (255, 220, 90, 255), (255, 255, 230, 255))
    make_dot("fx_ember.png", 2, (255, 130, 30, 255))
    make_dot("fx_dust.png", 6, (170, 155, 130, 160))
    make_dot("fx_smoke.png", 8, (90, 90, 95, 150))
    make_swoosh()
    make_parcel()
    make_chain()
    make_firecracker()
    make_blast()
    make_mud()
    make_glass()
    make_ring("fx_exhaust.png", (70, 70, 75, 230), (130, 130, 135, 230), 3)
    make_can()
    make_muzzle()
    make_bullet()
    make_cane()
    make_heal()
    make_stars()


def main():
    """Génère tous les sprites."""
    OUTPUT_DIR.mkdir(parents=True, exist_ok=True)
    make_floor("asphalt.png", asphalt_texture(random.Random(1)))
    make_floor("pavement.png", pavement_texture(random.Random(2), HALF_H))
    make_sidewalk()
    make_manhole()
    make_metro()
    make_character("player.png", PLAYER, PLAYER_COLORS)
    make_character("enemy_fast.png", FAST_ENEMY, FAST_COLORS)
    make_character("enemy_heavy.png", HEAVY_ENEMY, HEAVY_COLORS)
    make_character("civilian.png", CIVILIAN, CIVILIAN_COLORS)
    make_character("player_gang.png", GANG, GANG_COLORS)
    make_character("player_chopper.png", CHOPPER, CHOPPER_COLORS)
    make_character("player_motocross.png", MOTOCROSS, MOTOCROSS_COLORS)
    make_character("player_female.png", FEMALE_BIKER, FEMALE_BIKER_COLORS)
    make_character("player_delivery.png", DELIVERY_RIDER, DELIVERY_RIDER_COLORS)
    make_boss()
    make_police()
    make_granny()
    make_car()
    make_building("building_brick.png", (150, 72, 56), "brick", 11)
    make_building("building_concrete.png", (142, 142, 138), "concrete", 12)
    make_building("building_stucco.png", (204, 182, 140), "stucco", 13)
    make_effects()
    print(f"Sprites générés dans {OUTPUT_DIR}")


if __name__ == "__main__":
    main()
