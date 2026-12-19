#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include "menu.h"

#define COUNT(array) (sizeof(array) / sizeof((array)[0]))
#define html(s) fputs((s), out)
#define emit(...) fprintf(out, __VA_ARGS__)

typedef enum { Plate, Grove, Fridge, Dial, Picnic } Style;
typedef struct { Text dir, css, name, color, type; } Design;
static const Design styles[] = {
    [Plate]   = {"buttercup/", "buttercup", "Buttercup",     "#fff6cf", "shrikhand"},
    [Grove]   = {"grove/",  "grove",     "Lemon Grove",   "#f8f8e9", "dmserifdisplay"},
    [Fridge]  = {"fridge/", "notes",     "Kitchen Notes", "#f1e9fa", "caveat"},
    [Dial]    = {"dial/",   "two",       "For Two",       "#dff3ea", "figtree"},
    [Picnic]  = {"picnic/", "picnic",    "Peach Picnic",  "#fff1ea", "bricolagegrotesque"},
};
typedef struct { Style style; bool compare, whole; Meal meal; } Page;

static void path(FILE *out, Page page) {
    Meal meal = page.meal;
    emit("/%s%s", page.compare ? "compare/" : "", styles[page.style].dir);
    if (meal.dish == Menu && !page.whole) return;
    html(recipes[meal.dish].slug);
    if (meal.amount) emit("-%d", meal.amount);
    html(page.whole ? "-whole.html" : ".html");
}
static void link_to(FILE *out, Page page, const char *css) {
    emit("<a class=\"%s\" href=\"", css);
    path(out, page);
    html("\"");
}
static void install_button(FILE *out, Page page) {
    if (page.meal.dish == Menu) {
        html("<button type=button class=save-app popovertarget=install aria-haspopup=dialog>Install</button>");
    }
}
static void compare_bar(FILE *out, Page page) {
    html("<nav class=compare aria-label='Compare designs'><details open>"
         "<summary>Designs<svg viewBox='0 0 16 16' aria-hidden=true><path d='m4 6 4 4 4-4'/></svg></summary><div>");
    for (Style s = Plate; s <= Picnic; ++s) {
        Page other = page;
        other.style = s;
        link_to(out, other, "style-link");
        emit(" aria-label='%c · %s'%s>%c<span aria-hidden=true>%s</span></a>", 'A'+(int)s,
             styles[s].name, s == page.style ? " aria-current=page" : "", 'A'+(int)s, styles[s].name);
    }
    html("<a href='/guide/' class=guide>Guide</a>");
    install_button(out,page);
    html("</div></details></nav>");
}
static void start(FILE *out, Page p) {
    const Design *s = &styles[p.style];
    html("<!doctype html><html lang=en><head><meta charset=utf-8>"
         "<meta name=viewport content='width=device-width,initial-scale=1,viewport-fit=cover'>");
    emit("<title>%s · %s</title><meta name=theme-color content='%s'>", recipes[p.meal.dish].name, s->name, s->color);
    emit("<link rel=preload href='/fonts/%s.woff2' as=font type='font/woff2' crossorigin>", s->type);
    emit("<link rel=manifest href='/%sapp.webmanifest'><link rel=apple-touch-icon sizes=180x180 href='/icons/%s-180.png'>"
         "<link rel=icon type='image/png' sizes=192x192 href='/icons/%s-192.png'>"
         "<meta name=mobile-web-app-capable content=yes><meta name=apple-mobile-web-app-capable content=yes>"
         "<meta name=apple-mobile-web-app-status-bar-style content=default>"
         "<meta name=apple-mobile-web-app-title content='%s'>",s->dir,s->css,s->css,s->name);
    emit("<link rel=stylesheet href=/kitchen.css><link rel=stylesheet href=/%s.css>"
         "<script src=/cook.js defer></script></head><body class='%s %s'>",s->css,s->css,p.meal.dish == Menu ? "home" : "detail");
    if (p.compare) compare_bar(out, p);
}
static void portion(FILE *out, Page p) {
    html("<div class=portion><span>");
    if (p.meal.dish == Pork) html(p.whole ? "Estimate for 4 steaks" : "Estimate for 2 steaks");
    else html("Nutrition estimate");
    html("</span><nav aria-label='Nutrition per portion'>");
    for (int i = 0; i < 2; ++i) {
        Page other = p;
        other.whole = i != 0;
        link_to(out, other, "serving");
        emit("%s>%s pan</a>", other.whole == p.whole ? " aria-current=true" : "", i ? "Whole" : "Half");
    }
    html("</nav></div>");
}
static int rounded(double n) { return (int)(n + 0.50000001); }

static void stats(FILE *out, Meal meal, bool whole) {
    Macros m = nutrition(meal, whole);
    emit("<dl class=stats><div><dt>kcal</dt><dd>%d</dd></div>"
         "<div><dt>Protein</dt><dd>%d<span>g</span></dd></div>"
         "<div><dt>Carbs</dt><dd>%d<span>g</span></dd></div>"
         "<div><dt>Fat</dt><dd>%d<span>g</span></dd></div></dl>",
         rounded(m.kcal), rounded(m.protein), rounded(m.carbs), rounded(m.fat));
}
static void photo(FILE *out, Page page, bool thumbnail) {
    const Recipe *r = &recipes[page.meal.dish];
    // Match the visible crop, including its height when object-fit covers a tall card.
    Text sizes = "(max-width: 700px) 30vw, (max-width: 1000px) 25vw, 360px";
    if (page.style == Grove) sizes = "(max-width: 700px) 32vw, (max-width: 1050px) 37vw, 290px";
    if (page.style == Dial) sizes = "(max-width: 700px) 32vw, 177px";
    if (page.style == Plate) sizes = "(max-width: 700px) 31vw, (max-width: 1000px) 24vw, 285px";
    if (thumbnail) sizes = "(max-width: 700px) 107px, 145px";
    emit("<img src='/img/%s-440.webp' srcset='/img/%s-440.webp 440w, /img/%s.webp 960w' "
         "sizes='%s' width=440 height=440 alt=''>", r->photo, r->photo, r->photo, sizes);
}
static void duration(FILE *out, Meal m) {
    int extra = (m.dish == Menemen || scramble(m.dish)) && m.amount >= 8 ? 2 : 0;
    emit("<span class=duration><svg viewBox='0 0 24 24' aria-hidden=true><circle cx='12' cy='12' r='9'/>"
         "<path d='M12 6v6l4 2'/></svg>%d min</span>", recipes[m.dish].minutes + extra);
}
static void menu(FILE *out, Page p) {
    html("<main class=menu><header class=mast><h1>");
    html(styles[p.style].name);
    html("</h1>");
    portion(out,p);
    html("</header><div class=choices>");
    for (size_t i = 0; i < COUNT(picks); ++i) {
        Page choice = p;
        choice.meal = picks[i];
        Dish d = choice.meal.dish;
        link_to(out, choice, "dish");
        html("><div class=picture>");
        photo(out,choice,false);
        html("</div><div class=caption><div class=title>");
        emit("<h2>%s</h2>", recipes[d].name);
        duration(out,choice.meal);
        html("</div>");
        emit("<p>%s</p>", notes[i]);
        stats(out, choice.meal,p.whole);
        html("</div><span class=go aria-hidden=true><svg viewBox='0 0 24 24'><path d='M4 12h16m-7-7 7 7-7 7'/></svg></span></a>");
    }
    html("</div></main>");
}

static void option(FILE *out, Page page, Meal choice, const char *label) {
    bool active = page.meal.dish == choice.dish && page.meal.amount == choice.amount;
    page.meal = choice;
    link_to(out,page,"option");
    emit("%s>%s</a>", active ? " aria-current=true" : "", label);
}
static void egg_count(FILE *out, Page p) {
    int eggs = p.meal.amount;
    html("<div class=eggs>");
    if (eggs > 1) {
        Page less = p;
        --less.meal.amount;
        link_to(out,less,"option");
        html(" aria-label='One fewer egg'>−</a>");
    } else html("<span class=limit>−</span>");
    emit("<strong>%d egg%s</strong>",eggs,eggs == 1 ? "" : "s");
    if (eggs < 10) {
        Page more = p;
        ++more.meal.amount;
        link_to(out,more,"option");
        html(" aria-label='One more egg'>+</a>");
    } else html("<span class=limit>+</span>");
    html("<span class=presets>");
    if (eggs == 5) option(out,p,(Meal){p.meal.dish,10},"Use 10 eggs");
    else if (eggs == 10) option(out,p,(Meal){p.meal.dish,5},"Use 5 eggs");
    else {
        option(out,p,(Meal){p.meal.dish,5},"5 eggs");
        option(out,p,(Meal){p.meal.dish,10},"10 eggs");
    }
    html("</span></div>");
}
static void variants(FILE *out, Page p) {
    Dish d = p.meal.dish;
    if (d == Pork) return;
    html("<section class=variants aria-label='Choose ingredients'>");
    if (d == Menemen) {
        egg_count(out,p);
    } else if (scramble(d)) {
        int n = p.meal.amount ? p.meal.amount : 5;
        html("<div class=options>");
        option(out,p,(Meal){Scramble,n},"All three");
        option(out,p,(Meal){EggRice,n},"Eggs + rice");
        option(out,p,(Meal){EggFeta,n},"Eggs + feta");
        option(out,p,(Meal){RiceFeta,0},"Rice + feta");
        option(out,p,(Meal){Eggs,n},"Just eggs");
        html("</div>");
        if (d != RiceFeta) egg_count(out,p);
        if (d == Eggs) html("<p>For an uneven split, make 9 or 10 eggs. Serve 8 on one plate and the rest on the other.</p>");
        if (d == Scramble) html("<p>Five to share on a light night. Ten for a big appetite.</p>");
    } else {
        int n = p.meal.amount;
        bool b = beans(d);
        Dish with_chili = brats(d) ? (fried(d) ? ChiliBoth : ChiliBrats) : ChiliEggs;
        Dish with_beans = brats(d) ? (fried(d) ? BeansBoth : BeansBrats) : BeansEggs;
        html("<div class=options><span>Base</span>");
        option(out,p,b ? (Meal){with_chili,800} : p.meal, "Chili con carne");
        option(out,p,(Meal){with_beans,500},"Kidney beans");
        html("</div><div class=options><span>On top</span><div class=toppings>");
        option(out,p,(Meal){b ? BeansEggs : ChiliEggs,n},"Fried eggs");
        option(out,p,(Meal){b ? BeansBrats : ChiliBrats,n},"Sausages");
        option(out,p,(Meal){b ? BeansBoth : ChiliBoth,n},"Eggs + sausages");
        if (!b) option(out,p,(Meal){ChiliTuna,n},"Mexican tuna");
        html("</div></div>");
        if (!b) {
            html("<div class=options><span>Tin size</span>");
            option(out,p,(Meal){d,500},"500 g");
            option(out,p,(Meal){d,750},"750 g");
            option(out,p,(Meal){d,800},"800 g");
            html("</div>");
        }
    }
    html("</section>");
}
#include "method.h"

static void recipe(FILE *out, Page p) {
    Dish d = p.meal.dish;
    Page back = p;
    back.meal = (Meal){Menu,0};
    html("<main class=recipe><header class=bar>");
    link_to(out,back,"back");
    html("><svg viewBox='0 0 24 24' aria-hidden=true><path d='M20 12H4m7-7-7 7 7 7'/></svg>All meals</a>");
    emit("<span class=wordmark>%s</span>", styles[p.style].name);
    html("<a class=jump href='#method'>Steps</a></header><div class=split><div class=prep>"
         "<div class=overview><div class=picture>");
    photo(out,p,true);
    html("</div><div class=title>");
    emit("<h1>%s</h1>",recipes[d].name);
    duration(out,p.meal);
    html("</div></div><div class=nutrition>");
    portion(out,p);
    stats(out,p.meal,p.whole);
    html("</div>");
    variants(out,p);
    ingredients(out,p.meal);
    html("</div><section id=method><div class=method-head><h2>Steps</h2>"
         "<button class=enhance id=focus type=button>Cook mode</button></div><ol>");
    method(out,p.meal);
    html("</ol></section></div></main>");
}
static void footer(FILE *out, Page page) {
    if (page.meal.dish == Menu) {
        const Design *s = &styles[page.style];
        emit("<div id=install popover role=dialog aria-labelledby=save-title>"
             "<img width=72 height=72 alt='' src='/icons/%s-180.png' loading=lazy>"
             "<h2 id=save-title>Save %s</h2>",s->css,s->name);
        html("<p>On iPhone or iPad, open this menu in Safari.</p><ol>"
             "<li>Tap <b>Share</b> <svg viewBox='0 0 24 24' aria-hidden=true>"
             "<path d='M8 9H4v12h16V9h-4M12 15V2m-5 5 5-5 5 5'/></svg>. Look under <b>•••</b> or the page menu if needed.</li>"
             "<li>Tap <b>View More</b> if shown, then <b>Add to Home Screen</b>.</li>"
             "<li>Leave <b>Open as Web App</b> on and tap <b>Add</b>.</li>"
             "</ol><button type=button popovertarget=install popovertargetaction=hide>Got it</button></div>");
    }
    html("<footer>");
    if (!page.compare) install_button(out,page);
    html("<a href='/guide/#nutrition'>Nutrition estimates</a>");
    Page other = page;
    other.compare = !page.compare;
    link_to(out,other,"designs");
    if (page.compare) emit(">Use %s</a>", styles[page.style].name);
    else html(">Designs</a>");
    html("</footer><div id=dock hidden><div id=clocks></div><div id=notice></div></div>"
         "<div id=updates class=sr role=status></div></body></html>\n");
}

static void generate(Page p) {
    char filename[128];
    Meal meal = p.meal;
    Text prefix = p.compare ? "compare/" : "";
    Text suffix = p.whole ? "-whole.html" : ".html";
    Text dir = styles[p.style].dir;
    Text slug = recipes[meal.dish].slug;
    int length = meal.amount
        ? snprintf(filename,sizeof filename,"%s%s%s-%d%s",prefix,dir,slug,meal.amount,suffix)
        : snprintf(filename,sizeof filename,"%s%s%s%s",prefix,dir,slug,suffix);
    if (length < 0 || (size_t)length >= sizeof filename) exit(EXIT_FAILURE);
    FILE *_Owned _Nullable out = fopen(filename,"w");
    if (!out) { perror(filename); exit(EXIT_FAILURE); }
    start(out,p);
    if (meal.dish == Menu) menu(out,p);
    else recipe(out,p);
    footer(out,p);
    int failed = ferror(out);
    if (fclose(out) || failed) { perror(filename); exit(EXIT_FAILURE); }
}

// An icon launches the menu in the design that was on screen at installation.
static void manifest(const Design *s) {
    char name[64];
    Text dir = s->dir;
    int count = snprintf(name,sizeof name,"%sapp.webmanifest",dir);
    if (count < 0 || (size_t)count >= sizeof name) exit(EXIT_FAILURE);
    FILE *_Owned _Nullable out = fopen(name,"w");
    if (!out) { perror(name); exit(EXIT_FAILURE); }
    emit("{\"name\":\"%s\",\"short_name\":\"%s\",\"lang\":\"en\","
         "\"id\":\"/%s\",\"start_url\":\"/%s\",\"scope\":\"/\",\"display\":\"standalone\","
         "\"background_color\":\"%s\",\"theme_color\":\"%s\",\"icons\":["
         "{\"src\":\"/icons/%s-192.png\",\"type\":\"image/png\",\"sizes\":\"192x192\"},"
         "{\"src\":\"/icons/%s-512.png\",\"type\":\"image/png\",\"sizes\":\"512x512\",\"purpose\":\"any maskable\"}]}\n",
         s->name,s->name,dir,dir,s->color,s->color,s->css,s->css);
    int failed = ferror(out);
    if (fclose(out) || failed) { perror(name); exit(EXIT_FAILURE); }
}

static void pages(Meal meal) {
    for (Style s = Plate; s <= Picnic; ++s) {
        for (int i = 0; i < 4; ++i) generate((Page){s, (i & 2) != 0, (i & 1) != 0, meal});
    }
}
static void nutrition_table(FILE *out) {
    for (size_t i = 0; i < COUNT(labels); ++i) {
        const Label *row = &labels[i];
        Macros m = row->value;
        emit("<tr><th scope=row><a href='%s'>%s</a></th><td>%.0f</td><td>%g</td><td>%g</td><td>%g</td></tr>\n",
             row->link, row->name, m.kcal, m.protein, m.carbs, m.fat);
    }
}
int main(void) {
    for (size_t i = 0; i < COUNT(styles); ++i) manifest(&styles[i]);
    pages((Meal){Menu,0});
    pages((Meal){Pork,0});
    pages((Meal){RiceFeta,0});
    for (int n = 1; n <= 10; ++n) {
        pages((Meal){Menemen,n});
        pages((Meal){Scramble,n});
        pages((Meal){EggRice,n});
        pages((Meal){EggFeta,n});
        pages((Meal){Eggs,n});
    }
    for (Dish d = ChiliEggs; d <= BeansBrats; ++d) {
        pages((Meal){d,500});
        if (!beans(d)) {
            pages((Meal){d,750});
            pages((Meal){d,800});
        }
    }
    nutrition_table(stdout);
    return fflush(stdout) || ferror(stdout) ? EXIT_FAILURE : EXIT_SUCCESS;
}
