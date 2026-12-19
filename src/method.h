static void item(FILE *out, const char *name, int amount, const char *unit) {
    emit("<li><label><input type=checkbox><span>%s</span>",name);
    if (amount) emit("<b>%d%s</b>",amount,unit);
    html("</label></li>");
}

static void ingredients(FILE *out, Meal m) {
    Dish d = m.dish;
    html("<section class=ingredients><h2>For the whole pan</h2><ul>");
    if (d == Pork) {
        item(out,"4 pork neck steaks <small>Schweinenackensteaks</small>",grams(m,Neck)," g");
        item(out,"Olive or frying oil",grams(m,Oil)," g");
        item(out,"Salt and black pepper",0,"");
    } else if (d == Menemen) {
        item(out,"Ripe tomatoes",grams(m,Tomato)," g");
        item(out,"Mild green peppers <small>Sweet pointed peppers or sivri biber</small>",grams(m,Pepper)," g");
        item(out,m.amount == 1 ? "Egg" : "Eggs",m.amount,"");
        item(out,"Olive oil",grams(m,Oil)," g");
        item(out,"Salt and black pepper",0,"");
    } else if (scramble(d)) {
        if (rice(d)) {
            item(out,"Cooked rice <small>1 pouch of ready rice</small>",grams(m,Rice)," g");
            item(out,"Water",50," ml");
        }
        if (m.amount) item(out,m.amount == 1 ? "Egg" : "Eggs",m.amount,"");
        if (feta(d)) item(out,"Feta, drained",grams(m,Feta)," g");
        item(out,"Olive oil",grams(m,Oil)," g");
    } else {
        item(out,beans(d) ? "Canned kidney beans <small>Drained weight</small>" : "Chili con carne",m.amount," g");
        if (d == ChiliTuna) item(out,"Mexican tuna salad <small>Try Saupiquet Mexicana</small>",grams(m,Tuna)," g");
        if (brats(d)) item(out,"2 precooked bratwursts",grams(m,Sausage)," g");
        if (fried(d)) item(out,"Eggs",2,"");
        if (grams(m,Oil)) item(out,"Frying oil",grams(m,Oil)," g");
    }
    html("</ul></section>");
}

static void step(FILE *out, const char *title, const char *body, int seconds, const char *timer) {
    emit("<li><div><h3>%s</h3><p>%s</p>",title,body);
    if (seconds) {
        emit("<button class='enhance start' type=button data-seconds='%d' data-timer='%s'>"
             "<svg viewBox='0 0 24 24' aria-hidden=true><circle cx='12' cy='14' r='8'/>"
             "<path d='M9 2h6m-3 0v3m6 3 2-2m-8 4v4l3 2'/></svg>Start %d:%02d</button>",
             seconds,timer,seconds/60,seconds%60);
    }
    html("</div></li>");
}
static void pork_method(FILE *out) {
    step(out,"Heat the pan first",
        "Coat a wide pan with a thin film of oil. Warm it over medium heat while you season the meat.",0,"");
    step(out,"Season down the stack",
        "Salt the top steak, then add black pepper. Flip it onto a plate. Salt the flipped steak and the next one in the stack. Pepper both. Repeat down the stack and season the last bare side.",0,"");
    step(out,"Brown the first side",
        "Look for a shimmer in the oil, usually 2–3 minutes after seasoning. Lay the steaks flat in one layer. Work in batches if needed. Nudge them gently as they loosen. Give this side 5–6 minutes.",330,"First side");
    step(out,"Flip once",
        "When the edges turn opaque and the underside is brown, turn each steak. Cook the second side for 5–6 minutes.",330,"Second side");
    step(out,"Go back for the crust",
        "Turn back to the first side for another 2–3 minutes. Aim for lightly crisp edges. Lower the heat if the crust darkens too fast.",150,"Crisp edges");
    step(out,"Check the centre",
        "Use a thermometer in the thickest part of each steak. Once all reach 70 °C, keep them at or above that temperature for 2 minutes. Serve on a clean plate.",120,"Hold at 70 °C");
}
static void scramble_method(FILE *out, Meal m) {
    Dish d = m.dish;
    if (rice(d)) {
        step(out,"Loosen the rice",
            "Spread about 50 ml of water across the pan over medium heat. Break up the 250 g of cooked rice with a spatula. Spread it evenly and stir until it absorbs the water and steams.",180,"Rice");
    } else {
        step(out,"Warm the pan",
            feta(d) ? "Heat a nonstick pan over medium-low heat. Use a little of the olive oil now and save the rest for the feta."
                    : "Warm the olive oil in a nonstick pan over medium-low heat.",0,"");
    }
    if (d == EggRice) step(out,"Add the oil","Drizzle the olive oil over the hot rice and turn the heat down to medium-low.",0,"");
    if (m.amount) {
        if (m.amount == 1) {
            step(out,"Crack in the egg",rice(d) ? "Crack the egg over the rice and stir it through." :
                "Crack the egg straight into the pan and stir gently.",0,"");
        } else {
            step(out,"Crack and stir",rice(d) ? "Crack the eggs one at a time over the rice. Stir between eggs so the grains get coated." :
                "Crack the eggs into the pan one at a time. Stir between eggs and scrape along the bottom.",0,"");
        }
    }
    if (feta(d)) {
        step(out,"Press in the feta",
            "Add the whole 250 g of feta and drizzle the olive oil over it. Split the block into chunks, then press them flat with the spatula. Fold and press until little pieces run through the pan.",0,"");
    }
    if (m.amount) step(out,"Finish the scramble",
        "Keep scraping and folding over gentle heat. Check after 2 minutes and keep cooking until the eggs are set throughout. A big batch takes longer.",120,"Scramble");
    else step(out,"Fold and serve","Stir until the rice is steaming hot throughout and the feta has softened.",0,"");
}
static void menemen_method(FILE *out, int eggs) {
    step(out,"Prep the vegetables",
         "Halve the tomatoes and grate the cut sides into a bowl. Keep the juice and discard the skins. Deseed the peppers and slice them into thin rings.",0,"");
    step(out,"Soften the peppers",
         "Heat the olive oil in a wide frying pan over medium heat. Stir the peppers for about 4 minutes, until soft and fragrant.",240,"Peppers");
    step(out,"Cook down the tomatoes",
         "Add the tomatoes, their juice and a pinch of salt. Simmer uncovered for 7–9 minutes, stirring now and then. Draw a spatula through the sauce. The trail should close slowly.",480,"Tomatoes");
    step(out,eggs == 1 ? "Fold in the egg" : "Fold in the eggs",
         eggs == 1 ? "Turn the heat low. Crack the egg into the pan and break the yolk. Fold gently until the egg is set but still tender. Season with black pepper and serve straight away."
                   : "Turn the heat low. Crack the eggs into the sauce and break the yolks. Fold slowly, leaving soft yellow ribbons. Check after 2 minutes. Once the eggs are set, season with black pepper and serve straight away.",
         eggs == 1 ? 0 : 120,"Menemen");
}

static void chili_method(FILE *out, Dish d) {
    step(out, beans(d) ? "Pan 1 · Warm the beans" : d == ChiliTuna ? "Heat the chili" : "Pan 1 · Heat the chili",
         beans(d) ? "Drain the kidney beans. Add a splash of water and warm gently, stirring so they don’t catch. Check after 5 minutes. Keep warm while you finish the topping."
                  : "Empty the tin into a saucepan over medium heat. Stir right to the bottom. Check after 5 minutes and keep heating until piping hot throughout.",
         300,beans(d) ? "Beans" : "Chili");
    if (d == ChiliTuna) {
        step(out,"Fold in the tuna",
            "Take the chili off the heat. Tip in the entire 160 g tin of Mexican tuna salad, dressing and all. Fold it through gently so the flakes stay chunky.",0,"");
        return;
    }
    if (brats(d)) step(out,"Meanwhile, pan 2 · Brown the sausages",
        "Heat the oil over medium heat. Turn the precooked sausages often. Check at 5 minutes and follow the pack timing until hot in the centre. Set them on a clean plate.",300,"Sausages");
    if (fried(d)) step(out,brats(d) ? "Pan 2 · Fry the eggs" : "Meanwhile, pan 2 · Fry the eggs",
        brats(d) ? "Turn the heat down. Crack both eggs into the same pan without breaking the yolks. Check at 3 minutes. Leave the yolks facing up and cook gently until set."
                 : "Warm the oil in a second pan over medium-low heat. Crack in both eggs, keeping the yolks whole. Check at 3 minutes. Leave the yolks facing up and cook gently until set.",180,"Fried eggs");
    step(out,"Pile it up",fried(d) && brats(d) ? "Spoon the hot base into bowls. Lay the sausages on top and slide the eggs over them, sunny side up."
        : fried(d) ? "Spoon the hot base into bowls. Slide the fried eggs on top, sunny side up."
                   : "Spoon the hot base into bowls and lay the browned sausages on top.",0,"");
}
static void method(FILE *out, Meal m) {
    if (m.dish == Pork) pork_method(out);
    else if (m.dish == Menemen) menemen_method(out,m.amount);
    else if (scramble(m.dish)) scramble_method(out,m);
    else chili_method(out,m.dish);
}
