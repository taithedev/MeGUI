// More themes, one line each: the color of the window, two accents and a shape. theme.cpp works out the rest, so that every text on them can be read.
#pragma once

namespace mg {
// shape: ' ' as usual, 'r' round, 's' sharp, 'c' compact, 'o' outlined, 'f' flat, 'n' neon, 'g' liquid glass
struct ThemeRow { const char *name, *group; unsigned window, accent, accent2; char shape; };
inline constexpr ThemeRow MORE_THEMES[] = {
    // Woods and fields
    {"moss", "Nature", 0x171C14, 0x7A9B3E, 0xB5C77A, 'f'}, {"fern", "Nature", 0x101A15, 0x3F9A5B, 0x8FD19E, ' '}, {"birch", "Nature", 0xF6F4EE, 0x4D5B47, 0xA38B5F, 'f'}, {"cedar", "Nature", 0x211814, 0xB65C38, 0xDDA477, ' '},
    {"juniper", "Nature", 0x12191D, 0x4C7F8C, 0x9BC2B8, ' '}, {"sage", "Nature", 0xF1F4EC, 0x5E7A4E, 0x9DB38C, 'r'}, {"clover", "Nature", 0x0C1B12, 0x27A35A, 0xC5E86C, 'r'}, {"heather", "Nature", 0x1D1820, 0x9A6FA3, 0xD8B4D0, ' '},
    {"lichen", "Nature", 0x1A1D1A, 0x9BA777, 0xD6D7A4, 'f'}, {"wheat", "Nature", 0xFBF5E4, 0x9C6B14, 0xD8A840, 'f'}, {"barley", "Nature", 0x201B12, 0xC99B3F, 0xEBD08B, ' '}, {"thistle", "Nature", 0xF6F1F8, 0x7C4F92, 0xB48CC4, ' '},
    {"bracken", "Nature", 0x1C1610, 0xA8672A, 0x7C8C3A, 'f'}, {"willow", "Nature", 0xEFF5E8, 0x4F7F2F, 0x93B86A, 'r'}, {"mushroom", "Nature", 0xF3EEE8, 0x7D6250, 0xB79A83, 'r'}, {"bark", "Nature", 0x1A1412, 0x8E6B52, 0xC7A98F, 's'},
    {"poppy", "Nature", 0x1B1213, 0xDB3E2C, 0xF2A33A, ' '}, {"bluebell", "Nature", 0xF1F3FC, 0x4557B5, 0x8C9BE0, 'r'}, {"sunflower", "Nature", 0x1B170B, 0xF0B41C, 0x8A5A20, ' '}, {"iris", "Nature", 0x14121F, 0x6457C6, 0xE3B94A, ' '},
    {"magnolia", "Nature", 0xFDF6F5, 0xA84A66, 0xE0A3B0, 'r'}, {"cactus", "Nature", 0x141B17, 0x5FA777, 0xE77FA1, 'r'}, {"savanna", "Nature", 0x1F170E, 0xD98B2B, 0x7F9A4A, ' '}, {"tundra", "Nature", 0xEEF2F3, 0x47697A, 0x8FA9A5, 'f'},
    // Water
    {"lagoon", "Water", 0x08191E, 0x18A3A0, 0x7DE3CF, ' '}, {"abyss", "Water", 0x03070D, 0x2B6CB0, 0x3FD0C9, 's'}, {"coral", "Water", 0xFFF6F2, 0xC8432F, 0xF59A7F, 'r'}, {"kelp", "Water", 0x0D1713, 0x4B8B6B, 0xB6A14A, ' '},
    {"harbor", "Water", 0x14202B, 0xE0633A, 0x7FA8C4, ' '}, {"tide", "Water", 0xEDF6F8, 0x1B7285, 0x62B3BE, ' '}, {"iceberg", "Water", 0xF2F8FB, 0x2C6E9B, 0x89C2DA, 's'}, {"driftwood", "Water", 0xF4F0EA, 0x6F6152, 0x5B8A94, 'f'},
    {"pearl", "Water", 0xF8F6F4, 0x6B6A86, 0xC9AFB7, 'r'}, {"squid ink", "Water", 0x0E1014, 0x56689A, 0xD9D3C4, ' '}, {"marina", "Water", 0x0C1828, 0x2F8FE0, 0xF4F1DE, ' '}, {"reef", "Water", 0x0A1B22, 0xFF7058, 0x35C9C0, ' '},
    {"fjord", "Water", 0x1B2530, 0x6E9CB5, 0xC2D3D9, 'f'}, {"seafoam", "Water", 0xEFFAF5, 0x1F7F68, 0x7CCBB2, 'r'}, {"brine", "Water", 0x111C1C, 0x8BB8A8, 0xE2C290, 'c'}, {"trench", "Water", 0x070C14, 0x5B7FFF, 0x41E0B0, ' '},
    // Stone, metal and cloth
    {"slate", "Material", 0x20252B, 0x7893A8, 0xB9C7D1, 'c'}, {"granite", "Material", 0x232323, 0xA3A3A3, 0xD7D2CB, 'c'}, {"basalt", "Material", 0x141516, 0xC2553A, 0x8D9296, 's'}, {"limestone", "Material", 0xF2EFE7, 0x5C6B57, 0xB3A77F, 'f'},
    {"copper", "Material", 0x1B1512, 0xC46A3C, 0x5FA08F, ' '}, {"brass", "Material", 0x1C1910, 0xB8963A, 0xE8D48A, 's'}, {"pewter", "Material", 0x2A2D30, 0x9FB0B8, 0xDCE1E3, 'c'}, {"titanium", "Material", 0xECEEF0, 0x3C4B59, 0x8497A6, 'c'},
    {"rust", "Material", 0x1D1411, 0xBF4B22, 0xE59A56, 'f'}, {"chalk", "Material", 0xFAFAF7, 0x3E5C76, 0xA9B4A2, 'f'}, {"blackboard", "Material", 0x1C2B26, 0xE9E4C9, 0xF2B8A0, 'f'}, {"linen", "Material", 0xF7F2E9, 0x8B5E3C, 0xBFA07A, 'f'},
    {"canvas", "Material", 0xF3EFE4, 0xB1452C, 0x2F5D73, 's'}, {"leather", "Material", 0x1F1612, 0xA65E2E, 0xD9B382, ' '}, {"velvet", "Material", 0x1A0E16, 0xA22C5E, 0xD9A05B, 'r'}, {"felt", "Material", 0x14301F, 0xE8C75A, 0xE3E7D3, 'r'},
    {"concrete", "Material", 0xE6E6E3, 0x36393B, 0xE8622C, 's'}, {"terracotta", "Material", 0xFAF1EA, 0xAE4C2B, 0xDC9B78, 'r'}, {"porcelain", "Material", 0xFCFCFD, 0x234E9C, 0x7E9FD6, 'r'}, {"jade", "Material", 0x0F1A17, 0x2E9E78, 0xBFE0C4, 'r'},
    {"obsidian", "Material", 0x0B0B0D, 0x8A8FA3, 0xD4D7E2, 's'}, {"amber", "Material", 0x1C1408, 0xE59A12, 0xFFD37A, ' '}, {"onyx", "Material", 0x000000, 0xE4E4E4, 0x8C8C8C, 'o'}, {"marble", "Material", 0xF7F7F6, 0x55524C, 0xB9975B, ' '},
    // Kitchen
    {"espresso", "Food", 0x15100D, 0xA6713F, 0xE6CFA9, ' '}, {"matcha", "Food", 0xF3F6E9, 0x5B7F2B, 0xA9C46C, 'r'}, {"blueberry", "Food", 0x14152A, 0x5767D6, 0xB3A4F0, 'r'}, {"raspberry", "Food", 0x200F18, 0xD63A6E, 0xF5A8B8, 'r'},
    {"lemon", "Food", 0xFFFCE8, 0x7A6400, 0xE7C81F, 'r'}, {"lime", "Food", 0x111A0A, 0xA5D62B, 0xE8F59B, 'r'}, {"tangerine", "Food", 0xFFF7EE, 0xC25400, 0xFF9B3D, 'r'}, {"plum", "Food", 0x1B111B, 0x99407F, 0xDE9CC0, ' '},
    {"fig", "Food", 0x1C1519, 0x8C4A5E, 0xA8B56B, ' '}, {"pistachio", "Food", 0xF4F7EC, 0x557A3C, 0xB6A06B, 'r'}, {"cinnamon", "Food", 0xFBF3EC, 0x9A4A21, 0xD39A6A, 'r'}, {"vanilla", "Food", 0xFDF9EE, 0x8A6A3A, 0xDCC28A, 'r'},
    {"licorice", "Food", 0x111014, 0xE5447A, 0x46C8D8, 'r'}, {"mango", "Food", 0x1F150A, 0xFF9F1C, 0xE24E42, 'r'}, {"watermelon", "Food", 0x10201A, 0xF0506E, 0x5CC98A, 'r'}, {"avocado", "Food", 0x1A2014, 0x86A83C, 0xC79B6A, 'r'},
    {"chili", "Food", 0x1D0E0C, 0xE02B1F, 0x6FA03C, 's'}, {"saffron", "Food", 0x21140A, 0xF28A14, 0xF7CF6B, ' '}, {"cocoa", "Food", 0x221915, 0xB98A6A, 0xE9D6C5, 'r'}, {"oat", "Food", 0xF5F0E6, 0x74613F, 0xB9A67C, 'r'},
    {"beetroot", "Food", 0x1F0D17, 0xB92C62, 0xE7A6BE, ' '}, {"sorbet", "Food", 0xFFF5F3, 0xBF3F63, 0xF7B267, 'r'}, {"wasabi", "Food", 0x151A12, 0x9CC25A, 0xF0F3E0, 'c'}, {"rhubarb", "Food", 0xFBF3F1, 0xA9394A, 0x8AA45A, 'r'},
    // Places
    {"oslo", "Places", 0xF4F6F7, 0x2F4A5C, 0xC96A4A, 'f'}, {"kyoto", "Places", 0xF8F3EC, 0xA63A2E, 0x5B7553, 'f'}, {"lisbon", "Places", 0xFBF8F0, 0x1F5FA8, 0xE4B23C, ' '}, {"havana", "Places", 0x13201F, 0xF2805A, 0x54C5B6, 'r'},
    {"marrakesh", "Places", 0x24130E, 0xD9602F, 0x2E8F95, ' '}, {"reykjavik", "Places", 0x161C22, 0x68B0C8, 0xE86F51, ' '}, {"santorini", "Places", 0xFAFCFF, 0x1552A3, 0x6CA8E5, 'r'}, {"berlin", "Places", 0x161616, 0xF2C230, 0xC8C8C8, 's'},
    {"brooklyn", "Places", 0x1E1A19, 0xB44E3A, 0x7C96A0, 's'}, {"cairo", "Places", 0xF8F0DF, 0x99601A, 0x2B7A78, 'f'}, {"nairobi", "Places", 0x18190F, 0xC2882A, 0xB93F2B, ' '}, {"seoul", "Places", 0x12131A, 0xE8436F, 0x5AC8F5, 'r'},
    {"mumbai", "Places", 0x1D1224, 0xF08A24, 0xD13F8C, ' '}, {"vienna", "Places", 0xF9F5EF, 0x7B2D36, 0xB99A5B, ' '}, {"helsinki", "Places", 0xF5F8FA, 0x1F5A8F, 0x8DB4C9, 'c'}, {"sydney", "Places", 0x0E1B2A, 0xF5A623, 0x57B8E8, 'r'},
    {"toledo", "Places", 0x1E1914, 0xA3834E, 0xC45B43, ' '}, {"bergen", "Places", 0x1A2126, 0xD5A24C, 0x86A9B5, 'f'}, {"lagos", "Places", 0x0F1B14, 0x19A862, 0xF6C945, ' '}, {"valencia", "Places", 0xFFF8EC, 0xB8560F, 0x3E7CB1, 'r'},
    // Sky and space
    {"orbit", "Space", 0x0E1118, 0x6C8CFF, 0xF2F4FA, 'c'}, {"mars", "Space", 0x1C100D, 0xD2552D, 0xF0B48A, ' '}, {"saturn", "Space", 0x1A1712, 0xCBA867, 0xE9DAB8, 'r'}, {"neptune", "Space", 0x0A1224, 0x3F6FF0, 0x7FD0F5, ' '},
    {"venus", "Space", 0xFCF5EA, 0xA0621F, 0xE8B86D, 'r'}, {"pulsar", "Space", 0x08080E, 0x9D7BFF, 0x3DE0E8, 'n'}, {"quasar", "Space", 0x0A0710, 0xFF5DA2, 0xFFB86B, 'n'}, {"cosmos", "Space", 0x11101C, 0x7E78D2, 0xE8A0BF, ' '},
    {"solstice", "Space", 0x1F1410, 0xF39C35, 0xF7DC9A, ' '}, {"equinox", "Space", 0xF3F1EC, 0x4A4E69, 0xC08552, ' '}, {"perseid", "Space", 0x0B0F1A, 0xA8C7FA, 0xFFE9A8, ' '}, {"zenith", "Space", 0xF3F8FF, 0x2158C7, 0x6FA8F7, ' '},
    {"dusk", "Space", 0x1B1726, 0xC77DA8, 0xF2B880, 'r'}, {"dawn", "Space", 0xFFF7F3, 0xB34D5C, 0xF0A978, 'r'}, {"twilight", "Space", 0x151829, 0x7689DE, 0xE39BC5, ' '}, {"overcast", "Space", 0xE9ECEF, 0x4A5A68, 0x8FA0AE, 'f'},
    {"stormfront", "Space", 0x1A1E24, 0x8FA6BD, 0xF1D05A, 'c'}, {"moonstone", "Space", 0x1D2026, 0xAEBBD0, 0xE8E3D3, 'r'}, {"starling", "Space", 0x101417, 0x4FA39A, 0x9B6BC2, ' '}, {"halo", "Space", 0xFDFDFB, 0x9A7B1C, 0xE4CB74, 'r'},
    // Seasons
    {"first frost", "Seasons", 0xF1F6FA, 0x3D6A93, 0x9FC0D8, ' '}, {"deep winter", "Seasons", 0x10161F, 0x9CC4E4, 0xE4EEF6, 'f'}, {"thaw", "Seasons", 0xEFF5F2, 0x3F7D74, 0x9CC8A8, 'r'}, {"april", "Seasons", 0xF7FAF0, 0x4C8A3B, 0xE3A6C0, 'r'},
    {"blossom", "Seasons", 0xFFF7F8, 0xB63E68, 0x7FAE6B, 'r'}, {"midsummer", "Seasons", 0xFFFBEA, 0x2D7D46, 0xF2B705, 'r'}, {"august", "Seasons", 0x1E1A10, 0xE5A72E, 0x5F9B66, ' '}, {"harvest", "Seasons", 0x20160E, 0xD0712A, 0xE5C15D, ' '},
    {"october", "Seasons", 0x1A1311, 0xC8501E, 0x8D7B45, 'f'}, {"bonfire", "Seasons", 0x160E0C, 0xF26A1B, 0xFFC857, ' '}, {"november", "Seasons", 0x202022, 0x98867A, 0xC5B9AC, 'f'}, {"advent", "Seasons", 0x11201A, 0xC8352F, 0xE2BE63, 'r'},
    {"new year", "Seasons", 0x0C0D14, 0xE6C463, 0xF6F1E1, ' '}, {"monsoon", "Seasons", 0x12201F, 0x4E9C98, 0xB9CC8B, ' '}, {"heatwave", "Seasons", 0x230F12, 0xFF5B3A, 0xFFB23E, ' '}, {"snowdrop", "Seasons", 0xFAFCFA, 0x3B7A57, 0xA7C7B0, 'r'},
    // Programs
    {"compiler", "Work", 0x1A1C1F, 0x5C9DED, 0x8BC48A, 'c'}, {"debugger", "Work", 0x1C1A1D, 0xE2574C, 0xE8B04A, 'c'}, {"linter", "Work", 0xF8F8F8, 0x7A5AC2, 0x3C9D8D, 'c'}, {"diff", "Work", 0x15191C, 0x3FB76B, 0xE05561, 'c'},
    {"notebook", "Work", 0xFDFCF7, 0x2D4F9E, 0xC94F4F, 'f'}, {"ledger", "Work", 0xF5F7F2, 0x24613F, 0x8B7A3E, 'c'}, {"spreadsheet", "Work", 0xFBFCFB, 0x1E7145, 0x5E9F7A, 'c'}, {"drafting", "Work", 0xF1F4F6, 0x2660A4, 0xDB5A42, 's'},
    {"blueprint", "Work", 0x123456, 0xE8F1FA, 0x9CC6EE, 'o'}, {"dispatch", "Work", 0x17191D, 0xF0803C, 0x7DA7D9, 'c'}, {"control room", "Work", 0x14181A, 0x35C28D, 0xE9B949, 'c'}, {"mission", "Work", 0x0F1316, 0xF4F4F0, 0xE4572E, 's'},
    {"newsroom", "Work", 0xFFFFFF, 0xB3131B, 0x1C1C1C, 'f'}, {"library", "Work", 0xF7F1E5, 0x5B3A29, 0x3F6B5B, ' '}, {"clinic", "Work", 0xF7FBFC, 0x13788B, 0x74BFC9, 'r'}, {"lab", "Work", 0xF6F8FA, 0x3056D3, 0x13A38B, 'c'},
    {"workshop", "Work", 0x25211C, 0xE3A02C, 0x9AA7A8, 's'}, {"warehouse", "Work", 0x2B2C2A, 0xF4B400, 0xD8D8D0, 's'}, {"night shift", "Work", 0x0D0F12, 0xC98A4B, 0x6F8F9F, 'c'}, {"studio", "Work", 0x1D1D1F, 0xF25C54, 0xF7B267, 'c'},
    {"mixing desk", "Work", 0x202124, 0x59C3C3, 0xF45B69, 'c'}, {"darkroom", "Work", 0x120606, 0xD93A2B, 0xE58B7B, 's'}, {"gallery", "Work", 0xFFFFFF, 0x111111, 0x8A8A8A, 'f'}, {"courtroom", "Work", 0x1B1614, 0x9B7B4F, 0xD8CBB4, ' '},
    // Games
    {"dungeon", "Games", 0x17151A, 0xB58B3A, 0x7E6BB0, 's'}, {"tavern", "Games", 0x20160F, 0xD58A36, 0xA84632, ' '}, {"knight", "Games", 0x1A1D24, 0xB9C3D3, 0xB3342E, 's'}, {"wizard", "Games", 0x15122A, 0x8B6BE8, 0xF4D35E, 'r'},
    {"ranger", "Games", 0x141C14, 0x6E9F4B, 0xC59A5B, ' '}, {"rogue", "Games", 0x121214, 0x9E2A3A, 0x8C93A0, 's'}, {"cleric", "Games", 0xFBF8F1, 0x9A7420, 0x5D86B5, 'r'}, {"dragon", "Games", 0x180C0C, 0xE8431F, 0xE8B23A, 's'},
    {"goblin", "Games", 0x141A10, 0x7FB23A, 0xD7863C, ' '}, {"mana", "Games", 0x0C1226, 0x3D7BFF, 0x9FD8FF, 'r'}, {"stamina", "Games", 0x0F1C12, 0x4FC04F, 0xF3E36B, 'r'}, {"health bar", "Games", 0x1A1010, 0xE5383B, 0xF5A3A3, 'r'},
    {"loot", "Games", 0x16121F, 0xF0A63C, 0xA45EE5, ' '}, {"raid", "Games", 0x11151B, 0xE0653A, 0x5FA8D3, 'c'}, {"arena", "Games", 0x1C1412, 0xDE5B3C, 0xE8D9B5, 's'}, {"arcade cabinet", "Games", 0x0C0A18, 0xFF3D7F, 0xFFE14D, 'n'},
    {"handheld", "Games", 0xC9D3A0, 0x2F4A1E, 0x5C7A34, 's'}, {"cartridge", "Games", 0xD9D7D2, 0x8C1D40, 0x4B4A6B, 's'}, {"pixel", "Games", 0x1A1C2C, 0x41A6F6, 0xFFCD75, 's'}, {"speedrun", "Games", 0x101010, 0x2EE6A6, 0xF5D547, 'c'},
    {"racing", "Games", 0x141416, 0xE10600, 0xF5F5F5, 's'}, {"stealth", "Games", 0x0C0F0E, 0x5E8C7A, 0xB6C2B7, 's'}, {"sniper", "Games", 0x1A1C17, 0x8C9A5B, 0xD9643A, 'c'}, {"space station", "Games", 0x10161C, 0x4CB5E5, 0xF08A4B, 'c'},
    {"cozy farm", "Games", 0xFBF6E6, 0x5E8A2E, 0xD07B3F, 'r'}, {"tide pool", "Games", 0xEAF6F6, 0x18778A, 0xEE8866, 'r'}, {"haunted", "Games", 0x14101A, 0x8E6CC7, 0xE8772E, ' '}, {"mech", "Games", 0x1E2226, 0xF2A91E, 0x72A1BF, 's'},
    // Neon
    {"laser", "Neon", 0x08080C, 0xFF2D55, 0x00E0FF, 'n'}, {"acid", "Neon", 0x0A0C06, 0xC6FF1A, 0xFF4FD8, 'n'}, {"plasma", "Neon", 0x0C0616, 0xC44DFF, 0xFF8A3D, 'n'}, {"ultraviolet", "Neon", 0x0A0618, 0x7A3CFF, 0x39E5FF, 'n'},
    {"infrared", "Neon", 0x100506, 0xFF3B30, 0xFF9F0A, 'n'}, {"hot pink", "Neon", 0x12070E, 0xFF3EA5, 0xFFD1E8, 'n'}, {"electric blue", "Neon", 0x050A14, 0x1F8BFF, 0x7BF1FF, 'n'}, {"toxic", "Neon", 0x070C08, 0x39FF6A, 0xE4FF3C, 'n'},
    {"tokyo rain", "Neon", 0x0B0D18, 0xF9487F, 0x4AD6E8, 'n'}, {"night market", "Neon", 0x120C10, 0xFF6A3D, 0xFFD23F, 'n'}, {"karaoke", "Neon", 0x130A1A, 0xF557C1, 0x6FE7F2, 'n'}, {"signal", "Neon", 0x0A0D10, 0x18E0A2, 0xFFC53D, 'n'},
    // Paper and print
    {"newsprint", "Paper", 0xEFECE4, 0x1F1F1F, 0x9B2D20, 's'}, {"letterpress", "Paper", 0xFBF8F2, 0x20324A, 0xB5533C, 's'}, {"parchment", "Paper", 0xF3E7CB, 0x6A3D1B, 0x8F6F33, 'f'}, {"manila", "Paper", 0xF7E9C6, 0x4E4A3C, 0xB0503A, 'f'},
    {"index card", "Paper", 0xFFFFFB, 0xC23B4A, 0x4A86C5, 's'}, {"typewriter", "Paper", 0xF4F1EA, 0x2B2B2B, 0xA33327, 's'}, {"stamp", "Paper", 0xF6F1E7, 0x7A2A3E, 0x2E6171, 's'}, {"risograph", "Paper", 0xF7F4EF, 0xD63E5C, 0x1E5AA8, 'f'},
    {"watercolor", "Paper", 0xFCFBF8, 0x3A7CA5, 0xE8A0A8, 'r'}, {"kraft", "Paper", 0xD9BE98, 0x3B2A1A, 0x7A3E1F, 's'}, {"origami", "Paper", 0xFBF7F4, 0xC8452F, 0x2F6F73, 's'}, {"ink wash", "Paper", 0xF2F1EE, 0x34373C, 0x85898F, 'f'},
    // As plain as it gets
    {"plain white", "Plain", 0xFFFFFF, 0x2563C9, 0x6B9BE8, 'f'}, {"plain gray", "Plain", 0xEDEDED, 0x3A3A3A, 0x7A7A7A, 'f'}, {"plain dark", "Plain", 0x1C1C1C, 0x4D8BEA, 0x8CB4F0, 'f'}, {"plain black", "Plain", 0x000000, 0xFFFFFF, 0xA0A0A0, 'f'},
    {"wireframe", "Plain", 0xFFFFFF, 0x222222, 0x777777, 'o'}, {"wireframe dark", "Plain", 0x101010, 0xEDEDED, 0x9A9A9A, 'o'}, {"outline blue", "Plain", 0xFAFCFF, 0x1A4FBA, 0x5C86DA, 'o'}, {"outline green", "Plain", 0x0C120E, 0x57D08B, 0xA5E8C2, 'o'},
    {"compact light", "Plain", 0xF6F7F8, 0x2C6BC7, 0x6A9BE0, 'c'}, {"compact dark", "Plain", 0x202225, 0x5B9BE8, 0x95BFF0, 'c'}, {"round light", "Plain", 0xF9FAFB, 0x2E7D5B, 0x7DBB9F, 'r'}, {"round dark", "Plain", 0x1B1D21, 0x5CB893, 0x9FDCC3, 'r'},
    // Glass
    {"glass smoke", "Glass", 0x23262C, 0x8FA3B8, 0xD5DEE8, 'g'}, {"glass ocean", "Glass", 0x0B2A3C, 0x2FA4E0, 0x7FE0F0, 'g'}, {"glass forest", "Glass", 0x12291C, 0x45B26B, 0xB7E08A, 'g'}, {"glass wine", "Glass", 0x2E0F1C, 0xD1436F, 0xF3A6B8, 'g'},
    {"glass amber", "Glass", 0x2C1C0A, 0xE8942A, 0xFFD27A, 'g'}, {"glass violet", "Glass", 0x1F1738, 0x8C72F0, 0xD5B8FF, 'g'}, {"glass day", "Glass", 0xF2F5FA, 0x2366D1, 0x7FB2F5, 'g'}, {"glass blush", "Glass", 0xFBEFF2, 0xBE3F6B, 0xF2A9BF, 'g'},
    {"glass meadow", "Glass", 0xEFF7EC, 0x3C7F35, 0xA5D07F, 'g'}, {"glass sand", "Glass", 0xF8F1E4, 0x9A5F1C, 0xE3B873, 'g'}, {"glass night", "Glass", 0x080A12, 0x5B8CFF, 0xA9C4FF, 'g'}, {"glass teal", "Glass", 0x08262A, 0x23B3AE, 0x9DEBDD, 'g'},
    // Teams and flags of color
    {"varsity", "Sport", 0x12203A, 0xE4B429, 0xF6F3E8, ' '}, {"home kit", "Sport", 0xFFFFFF, 0xC4122F, 0x1D2C5B, ' '}, {"away kit", "Sport", 0x18181B, 0xF26B21, 0xE9E9E9, ' '}, {"court", "Sport", 0x1B3A2F, 0xF2E8CF, 0xE07A3F, 'f'},
    {"rink", "Sport", 0xF4F9FC, 0xC32B36, 0x2A5DA8, ' '}, {"velodrome", "Sport", 0xF5EFE3, 0x1D4E89, 0xD9402E, 's'}, {"dugout", "Sport", 0x1B1F18, 0xB4793B, 0xDBD7C5, ' '}, {"podium", "Sport", 0x15161A, 0xD7B24A, 0xB9BEC6, ' '},
    {"regatta", "Sport", 0xF6FAFD, 0x0F4C81, 0xE8543F, ' '}, {"basecamp", "Sport", 0x1E2320, 0xE56B2F, 0x8CB59A, 'f'},
    // Instruments
    {"cello", "Music", 0x1E130E, 0xA94F26, 0xE0A867, ' '}, {"brass band", "Music", 0x1A1020, 0xDBA735, 0xC63D4B, ' '}, {"vinyl", "Music", 0x111111, 0xD64933, 0xEDE6D6, 'r'}, {"cassette", "Music", 0xEFE6D8, 0xC2412D, 0x2E6E73, 's'},
    {"synth", "Music", 0x16131C, 0xF0567A, 0x4CC9C0, 'c'}, {"grand piano", "Music", 0x0D0D0E, 0xF1EDE4, 0xB08D57, ' '}, {"jazz club", "Music", 0x17131B, 0xC98B3C, 0x5C78B8, ' '}, {"lullaby", "Music", 0xF6F4FB, 0x6A5FA8, 0xE3A9BE, 'r'},
};
} // namespace mg
