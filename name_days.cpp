#include "name_days.h"
#include "text.h"

#include <stdio.h>
#include <string.h>

// The Swedish calendar's names (namnlängden, as it is from 2027), a string for each month: the days end
// with |, and the names of a day have a comma between them. Some days have none.
static const char *const NAMES[12] = {
    // January
    "|Svea|Alfred,Alfrida|Rut|Hanna,Hannele|Kasper,Melker,Baltsar|August,Augusta|Erland|Gunnar,Gunder|"
    "Sigurd,Sigbritt|Jan,Jannike|Frideborg,Fridolf|Knut|Felix,Felicia|Laura,Lorentz|Hjalmar,Helmer|Anton,Tony|"
    "Hilda,Hildur|Henrik,Henry|Fabian,Sebastian|Agnes,Agneta|Vincent,Viktor|Frej,Freja|Erika,Eira|Paul,Pål|"
    "Bodil,Boel|Göte,Göta|Karl,Karla|Diana|Gunilla,Gunhild|Ivar,Joar|",
    // February
    "Max,Maximilian||Disa,Hjördis|Ansgar,Anselm|Agata,Agda|Dorotea,Doris|Rikard,Dick|Berta,Bert|"
    "Fanny,Franciska|Iris|Yngve,Inge|Evelina,Evy|Agne,Ove|Valentin|Sigfrid|Julia,Julius|Alexandra,Sandra|"
    "Frida,Fritiof|Gabriella,Ella|Vivianne|Hilding|Pia|Torsten,Torun|Mattias,Mats|Sigvard,Sivert|"
    "Torgny,Torkel|Lage|Maria,Maja||",
    // March
    "Albin,Elvira|Ernst,Erna|Gunborg,Gunvor|Adrian,Adriana|Tora,Tove|Ebba,Ebbe|Camilla|Siv,Saga|"
    "Torbjörn,Torleif|Edla,Ada|Edvin,Egon|Viktoria,Regina|Greger|Matilda,Maud|Kristoffer,Christel|"
    "Herbert,Gilbert|Gertrud|Edvard,Edmund|Josef,Josefina|Joakim,Kim|Bengt|Kennet,Kent|Gerda,Gerd|"
    "Gabriel,Rafael||Emanuel|Rudolf,Ralf|Malkolm,Morgan|Jonas,Jens|Holger,Holmfrid|Ester,Noa|",
    // April
    "Harald,Hervor|Gudmund,Ingemund|Ferdinand,Nanna|Marianne,Marlene|Irene,Irja|Vilhelm,William|Irma,Irmelin|"
    "Nadja,Tanja|Otto,Ottilia|Ingvar,Ingvor|Ulf,Ylva|Liv|Artur,Douglas|Tiburtius|Olivia,Oliver|"
    "Patrik,Patricia|Elias,Elis|Valdemar,Volmar|Olaus,Ola|Amalia,Amelie|Anneli,Annika|Allan,Glenn|Georg,Göran|"
    "Vega|Markus|Teresia,Terese|Engelbrekt|Ture,Tyra|Tyko|Mariana|",
    // May
    "Valborg|Filip,Filippa|John,Jane|Monika,Mona|Gotthard,Erhard|Marit,Rita|Carina,Carita|Åke|Reidar,Reidun|"
    "Esbjörn,Styrbjörn|Märta,Märit|Charlotta,Lotta|Linnea,Linn|Halvard,Halvar|Sofia,Sonja|Ronald,Ronny|"
    "Rebecka,Ruben|Erik|Maj,Majken|Karolina,Carola|Konstantin,Conny|Hemming,Henning|Desideria,Desirée|"
    "Ivan,Vanja|Urban|Vilhelmina,Vilma|Beda,Blenda|Ingeborg,Borghild|Yvonne,Jeanette|Vera,Veronika|"
    "Petronella,Pernilla|",
    // June
    "Gun,Gunnel|Rutger,Roger|Ingemar,Gudmar|Solbritt,Solveig|Bo,Mio|Gustav,Gösta|Robert,Robin|Eivor,Majvor|"
    "Börje,Birger|Svante,Boris|Bertil,Berthold|Eskil|Aina,Aino|Håkan,Hakon|Margit,Margot|Axel,Axelina|"
    "Torborg,Torvald|Björn,Bjarne|Germund,Görel|Linda|Alf,Alvar|Paulina,Paula|Adolf,Alice||David,Salomon|"
    "Rakel,Lea|Selma,Fingal|Leo|Peter,Petra|Elof,Leif|",
    // July
    "Aron,Mirjam|Rosa,Rosita|Aurora|Ulrika,Ulla|Laila,Ritva|Esaias,Jessika|Klas|Kjell|Jörgen,Örjan|"
    "André,Andrea|Eleonora,Ellinor|Herman,Hermine|Joel,Judit|Folke|Ragnhild,Ragnvald|Reinhold,Reine|Bruno|"
    "Fredrik,Fritz|Sara|Margareta,Greta|Johanna|Magdalena,Madeleine|Emma,Emmy|Kristina,Kerstin|Jakob|"
    "Jesper,Jasmine|Marta|Botvid,Seved|Olof,Olle|Algot,Vilgot|Helena,Elin|",
    // August
    "Per|Karin,Kajsa|Tage|Arne,Arnold|Ulrik,Alrik|Alfons,Inez|Dennis,Denise|Silvia,Sylvia|Roland|Lars|Susanna|"
    "Klara|Kaj|Uno|Stella,Estelle|Brynolf|Verner,Valter|Ellen,Lena|Magnus,Måns|Bernhard,Bernt|Jon,Jonna|"
    "Henrietta,Henrika|Signe,Signhild|Bartolomeus|Lovisa,Louise|Östen|Rolf,Raoul|Fatima,Leila|Hans,Hampus|"
    "Albert,Albertina|Arvid,Vidar|",
    // September
    "Samuel,Sam|Justus,Justina|Alfhild,Alva|Gisela|Adela,Heidi|Lilian,Lilly|Kevin,Roy|Alma,Hulda|"
    "Anita,Annette|Tord,Turid|Dagny,Helny|Åsa,Åslög|Sture|Ida,Ronja|Sigrid,Siri|Dag,Daga|Hildegard,Magnhild|"
    "Orvar|Fredrika|Elise,Lisa|Matteus|Maurits,Moritz|Tekla,Tea|Gerhard,Gert|Tryggve|Enar,Einar|Dagmar,Rigmor|"
    "Lennart,Leonard|Mikael,Mikaela|Helge|",
    // October
    "Ragnar,Ragna|Ludvig,Love|Evald,Osvald|Frans,Frank|Bror|Jenny,Jennifer|Birgitta,Britta|Nils|Ingrid,Inger|"
    "Harry,Harriet|Erling,Jarl|Valfrid,Manfred|Berit,Birgit|Stellan|Hedvig,Hillevi|Finn|Antonia,Toini|Lukas|"
    "Tore,Tor|Sibylla,Cassandra|Ursula,Yrsa|Marika,Marita|Severin,Sören|Evert,Eilert|Inga,Ingalill|"
    "Amanda,Rasmus|Sabina|Simon,Simone|Viola,Flora|Elsa,Isabella|Edit,Edgar|",
    // November
    "|Tobias,Tim|Hubert,Hugo|Sverker|Eugen,Eugenia|Gustav Adolf|Ingegerd,Ingela|Vendela|Teodor,Teodora|"
    "Martin,Martina|Mårten|Konrad,Kurt|Kristian,Krister|Emil,Emilia|Leopold|Vibeke,Viveka|Naemi,Naima|"
    "Lillemor,Moa|Elisabet,Lisbet|Pontus,Marina|Helga,Olga|Cecilia,Sissela|Klemens|Gudrun,Rune|Katarina,Katja|"
    "Linus|Astrid,Asta|Malte|Sune|Andreas,Anders|",
    // December
    "Oskar,Ossian|Beata,Beatrice|Lydia,Cornelia|Barbara,Barbro|Sven|Nikolaus,Niklas|Angela,Angelika|Virginia|"
    "Anna|Malin,Malena|Daniel,Daniela|Alexander,Alexis|Lucia|Sten,Sixten|Gottfrid|Assar|Stig|Abraham|"
    "Isak,Zackarias|Israel,Moses|Tomas|Natanael,Jonatan|Adam|Eva||Stefan,Staffan|Johannes,Johan|Benjamin|"
    "Natalia,Natalie|Abel,Set|Sylvester|",
};

// The date of a name that's written just like that.
static bool find(const char *name, uint8_t *month, uint8_t *day)
{
    const size_t length = strlen(name);
    for (int m = 0; m < 12; m++)
    {
        int d = 1;
        for (const char *p = NAMES[m]; *p;)
        {
            const size_t n = strcspn(p, ",|");
            if (n && n == length && !memcmp(p, name, n))
            {
                *month = m + 1, *day = d;
                return true;
            }
            d += p[n] == '|';
            p += n + 1;
        }
    }
    return false;
}

bool nameDayOf(const char *name, uint8_t *month, uint8_t *day)
{
    for (const char *p = name; *p;)
    {
        const size_t n = strcspn(p, " ");
        char word[24];
        if (n && n < sizeof(word))
        {
            snprintf(word, sizeof(word), "%.*s", (int)n, p);
            capitalizeFirst(word);
            if (find(word, month, day))
                return true;
        }
        p += n;
        p += *p == ' ';
    }
    return false;
}
