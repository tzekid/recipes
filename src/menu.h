// Immutable recipe data. All strings are authored HTML or URL-safe filenames.
typedef const char *_Static __null_terminated Text;
typedef enum {
    Menu, Pork, Menemen, Scramble, EggRice, EggFeta, RiceFeta, Eggs,
    ChiliEggs, ChiliTuna, ChiliBoth, ChiliBrats, BeansEggs, BeansBoth, BeansBrats,
} Dish;
typedef struct { Dish dish; int amount; } Meal; // variable egg count or base weight in grams
typedef struct { Text slug, name, photo; int minutes; } Recipe;

static const Recipe recipes[] = {
    [Menu]       = {"index",         "Dinner",                 "",             0},
    [Pork]       = {"pork",          "Pork steaks",            "pork",        20},
    [Menemen]    = {"menemen",       "Menemen",                "menemen",     18},
    [Scramble]   = {"scramble",      "Feta scramble",          "rice",        12},
    [EggRice]    = {"egg-rice",      "Eggs &amp; rice",       "egg-rice",    10},
    [EggFeta]    = {"egg-feta",      "Eggs &amp; feta",       "egg-feta",     8},
    [RiceFeta]   = {"rice-feta",     "Rice &amp; feta",       "rice-feta",    7},
    [Eggs]       = {"eggs",          "Scrambled eggs",         "eggs",         6},
    [ChiliEggs]  = {"chili-eggs",    "Chili &amp; eggs",      "beans",       10},
    [ChiliTuna]  = {"chili-tuna",    "Chili &amp; tuna",      "tuna",         8},
    [ChiliBoth]  = {"chili-both",    "Loaded chili",          "chili-both",  15},
    [ChiliBrats] = {"chili-brats",   "Chili &amp; sausages",  "chili-brats", 12},
    [BeansEggs]  = {"beans-eggs",    "Beans &amp; eggs",      "kidney",      10},
    [BeansBoth]  = {"beans-both",    "Loaded beans",          "kidney-both", 15},
    [BeansBrats] = {"beans-brats",   "Beans &amp; sausages",  "kidney-brats",12},
};

static const Meal picks[] = {{Pork, 0}, {Scramble, 5}, {ChiliEggs, 800}, {Menemen, 5}};
static const Text notes[] = {
    "Salt, black pepper and one last flip for crisp edges.",
    "Five eggs, warm rice and little crumbles of feta.",
    "Two fried eggs on top, or a tin of Mexican tuna.",
    "Soft eggs folded into tomatoes and green peppers.",
};

static bool rice(Dish d) { return d == Scramble || d == EggRice || d == RiceFeta; }
static bool feta(Dish d) { return d == Scramble || d == EggFeta || d == RiceFeta; }
static bool scramble(Dish d) { return d >= Scramble && d <= Eggs; }
static bool beans(Dish d) { return d >= BeansEggs; }
static bool fried(Dish d) {
    return d == ChiliEggs || d == ChiliBoth || d == BeansEggs || d == BeansBoth;
}
static bool brats(Dish d) {
    return d == ChiliBoth || d == ChiliBrats || d == BeansBoth || d == BeansBrats;
}

// Energy in kcal and macronutrients in grams, per 100 g of edible food.
// The guide uses the same table as the arithmetic. No rounded intermediate servings.
typedef struct { double kcal, protein, carbs, fat; } Macros;
typedef struct { Text name, link; Macros value; } Label;
typedef enum { Neck, Oil, Rice, Feta, Egg, Tomato, Pepper, Chili, Kidney, Tuna, Sausage } Ingredient;
#define REWE "https://www.rewe.de/shop/p/"
static const Label labels[] = {
    [Neck] = {"Boneless pork neck", "https://wurz.digitale-theke.com/product/schweinehals-roh-am-stueck/", {196,18.3,0,13.8}},
    [Oil] = {"Ybarra olive oil", REWE "ybarra-olivenoel-extra-virgin-250ml/8958997", {900,0,0,100}},
    [Rice] = {"Ben’s cooked long grain rice", REWE "ben-s-original-express-langkornreis-250g/9077840", {134,2.7,28,0.9}},
    [Feta] = {"Marka Hellas feta", REWE "marka-hellas-feta-200g/8291190", {276,16.5,0.7,23}},
    [Egg] = {"Hagenauerhof eggs", REWE "hagenauerhof-eier-freilandhaltung-huhn-hahn-10-stueck/7951031", {153,13,0.6,11}},
    [Tomato] = {"Fresh tomatoes", "https://www.rewe.de/lexikon/tomaten", {19,0.7,3.5,0.1}},
    [Pepper] = {"Mild green peppers", "https://www.bmi-rechner.net/kalorien-naehrwerte/kalorien-paprika-gruen.htm", {20,1,2.8,0.2}},
    [Chili] = {"Beste Wahl chili con carne", REWE "rewe-beste-wahl-chili-con-carne-800g/9827500", {80,6,7.8,1.9}},
    [Kidney] = {"REWE Bio kidney beans", REWE "rewe-bio-kidney-bohnen-255g/8979131", {99,7.4,13,0.6}},
    [Tuna] = {"Saupiquet Mexicana", REWE "saupiquet-thunfisch-salat-mexicana-160g/7237176", {197,10,8.3,13}},
    [Sausage] = {"Wolf Thüringer bratwurst", REWE "wolf-original-thueringer-rostbratwurst-4x100g/4216113", {265,14,1,22.6}},
};
#undef REWE

static int grams(Meal meal, Ingredient food) {
    Dish d = meal.dish;
    switch (food) {
    case Neck: return d == Pork ? 700 : 0;
    case Oil:
        if (d == Menemen) return 15;
        if (d == ChiliTuna) return 0;
        return d == Pork || scramble(d) ? 10 : 5;
    case Rice: return rice(d) ? 250 : 0;
    case Feta: return feta(d) ? 250 : 0;
    case Egg: return 50 * (scramble(d) || d == Menemen ? meal.amount : fried(d) ? 2 : 0);
    case Tomato: return d == Menemen ? 400 : 0;
    case Pepper: return d == Menemen ? 100 : 0;
    case Chili: return d >= ChiliEggs && !beans(d) ? meal.amount : 0;
    case Kidney: return beans(d) ? meal.amount : 0;
    case Tuna: return d == ChiliTuna ? 160 : 0;
    case Sausage: return brats(d) ? 200 : 0;
    }
    return 0;
}

static Macros nutrition(Meal meal, bool whole) {
    Macros m = {0};
    for (Ingredient food = Neck; food <= Sausage; ++food) {
        double factor = grams(meal, food) / (whole ? 100.0 : 200.0);
        Macros per = labels[food].value;
        m.kcal += factor * per.kcal;
        m.protein += factor * per.protein;
        m.carbs += factor * per.carbs;
        m.fat += factor * per.fat;
    }
    return m;
}
