"""The quest item of every gather quest: eight a chapter, each a part of a monster of the chapter's maps.

A line reads "monster number | item name | shape". The shapes are the functions of shapes.py.
"""

CHAPTERS = """
1
22|Ice Shard|crystals
21|Assassin's Dagger|dagger
20|Yeti Claw|paw
17|Cyclops Eye|eye
5|Hound Fang|fangs
16|Skeleton Bone|bone
8|Bull Horn|horn
10|Dark Crest|crest
2
46|Vepar Pearl|pearl
47|Valkyrie Feather|feather
52|Silver Scale Plate|scales
48|Lizard Tail|tail
34|Cursed Rune|rune
41|Cow Hide|pelt
37|Devil Horns|horns
40|Death Knight Helm|helm
3
62|Mutant Claw|claws
60|Bloody Wolf Pelt|pelt
57|Iron Wheel Cog|gear
58|Tantallos Tusks|tusks
61|Beam Lens|lens
69|Alquamos Feather|feather
147|Aegis Shield Shard|shield
148|Rogue Centurion Blade|sword
4
59|Zaikan Mask|mask
63|Death Beam Core|core
71|Mega Crust Shell|shell
70|Rainer Crown|crown
146|Blood Soldier Gauntlet|gauntlet
144|Death Angel Wing|wing
149|Necron Skull|skull
74|Alpha Crust Pincer|pincer
5
73|Drakan Scale|scales
72|Phantom Visor|helm
145|Centurion Medal|medal
160|Schriker Heart|heart
75|Great Drakan Wing|wing
308|Death Tree Root|root
307|Forest Orc Tooth|tooth
306|Death Rider Lance Tip|spearhead
6
305|Blue Golem Stone|rock
304|Witch Queen Staff Gem|gemstaff
309|Hell Maine Horns|horns
77|Phoenix Plume|plume
308|Death Tree Leaf|leaf
307|Orc Axe Head|axe
305|Golem Core|core
161|Kundun Sigil|medal
7
549|Bloody Orc Fang|fangs
550|Bloody Rider Spur|spur
551|Bloody Golem Heart|heart
552|Witch Queen Vial|vial
73|Drakan Claw|talon
70|Rainer Sting|stinger
71|Mega Crust Egg|eggs
72|Phantom Blade|sword
8
351|Splinter Wolf Fang|fangs
352|Iron Rider Bolt|arrows
353|Satyros Hoof|hoof
354|Blade Hunter Claw|talon
355|Kentauros Bow Charm|amulet
356|Gigantis Knuckle|knuckle
350|Berserker Cleaver|axe
357|Genocider Gear|gear
9
358|Persona Mask|mask
359|Twin Tale Stinger|stinger
360|Dreadfear Scale|scales
351|Splinter Wolf Mane|mane
353|Satyros Horns|horns
355|Kentauros Tail|tail
356|Gigantis Horn|horn
358|Persona Ring|ring
10
569|Venom Sac|sac
570|Scorpion Stinger|stinger
571|Orcus Plate|shield
573|Crypta Orb|core
574|Crypos Pincer|pincer
572|Gollock Gear|gear
575|Condra Stone|rock
576|Narcondra Crown|crown
11
441|Sapi-Unus Leaf|leaf
442|Sapi-Duo Root|root
447|Thunder Napin Seed|seed
444|Shadow Pawn Ring|ring
445|Shadow Knight Blade|sword
443|Sapi-Tres Bloom|bloom
446|Shadow Look Eye|eye
448|Ghost Napin Lantern|lantern
12
449|Blaze Napin Ember|ember
441|Sapi-Unus Thorn|talon
442|Sapi-Duo Seed|seed
447|Thunder Napin Bark|rock
445|Shadow Knight Crest|crest
446|Shadow Look Cloak|pelt
448|Ghost Napin Wisp|ember
444|Shadow Pawn Dagger|dagger
13
557|Sapi Queen Crown|crown
558|Ice Napin Crystal|crystals
559|Shadow Master Sigil|medal
443|Sapi-Tres Root|root
449|Blaze Napin Branch|leaf
557|Sapi Queen Bloom|bloom
558|Ice Napin Seed|seed
559|Shadow Master Gauntlet|gauntlet
14
454|Ice Walker Claw|claws
455|Mammoth Tusks|tusks
456|Ice Giant Heart|heart
457|Coolutin Scale|scales
458|Iron Knight Helm|helm
480|Zombie Hand|hand
482|Gladiator Buckle|medal
484|Slaughterer Cleaver|axe
15
486|Blood Assassin Dagger|dagger
489|Lava Giant Ember|ember
454|Ice Walker Shard|crystals
455|Mammoth Pelt|pelt
456|Ice Giant Hammer|hammer
457|Coolutin Fin|fin
480|Zombie Skull|skull
482|Gladiator Sword|sword
16
458|Iron Knight Gauntlet|gauntlet
484|Slaughterer Chain|chain
486|Assassin's Mask|mask
489|Lava Stone|rock
455|Mammoth Molar|tooth
456|Giant's Rune|rune
457|Coolutin Eye|eye
458|Iron Knight Shield|shield
17
480|Zombie Rib Cage|ribs
482|Gladiator Helm|helm
484|Slaughterer Hook|hook
486|Blood Vial|vial
489|Lava Core|core
454|Ice Walker Tail|tail
455|Mammoth Bone|bone
458|Iron Knight Lance|spearhead
18
459|Selupan Egg|eggs
459|Selupan Fang|fangs
364|Maya's Eye|eye
361|Nightmare Crown|crown
63|Death Beam Horn|horn
77|Phoenix Egg|eggs
309|Hell Maine Heart|heart
38|Balrog Horns|horns
19
361|Nightmare Blade|sword
364|Maya's Hand|hand
459|Selupan Wing|wing
38|Balrog Tail|tail
49|Hydra Head Scale|scales
35|Gorgon's Horn|horn
25|Ice Queen Sceptre|gemstaff
18|Gorgon Eye|eye
20
161|Illusion Mask|mask
77|Phoenix Heart|heart
38|Balrog Skull|skull
361|Nightmare Chain|chain
364|Maya's Tear|pearl
459|Selupan Crystal|crystals
309|Hell Maine Medal|medal
49|Hydra Fang|fangs
"""


def items():
    """[(chapter, monster, name, shape)] in the order of the chain."""
    result, chapter = [], 0
    for line in CHAPTERS.strip().splitlines():
        if line.isdigit():
            chapter = int(line)
        else:
            monster, name, shape = line.split("|")
            result.append((chapter, int(monster), name, shape))
    return result
