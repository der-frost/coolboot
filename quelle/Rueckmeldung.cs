using System;
using System.Collections.Generic;
using System.IO;
using System.Reflection;

namespace DxwndAlternative
{
    public enum Meldeart { Laeuft, LaeuftNicht, Wunsch }

    public static class Rueckmeldung
    {
        const string Projekt = "https://github.com/der-frost/coolboot";

        public const string Liste = Projekt + "/blob/HEAD/GAMES.md";

        public const string Lizenzen = Projekt + "/blob/HEAD/LIZENZEN.txt";

        public static string Modul(string nummer)
        {
            return "https://raw.githubusercontent.com/der-frost/coolboot/HEAD/module/" + nummer + ".txt";
        }

        public static string Adresse(string exe, Meldeart art)
        {
            string anfang = art == Meldeart.Laeuft ? "[works] " : art == Meldeart.LaeuftNicht ? "[doesn't work] " : "[request] ";
            return Projekt + "/issues/new?title=" + Uri.EscapeDataString(anfang + Spieleliste.Anzeigename(exe)) + "&body=" + Uri.EscapeDataString(Text(exe, art));
        }

        static string Text(string exe, Meldeart art)
        {
            var zeilen = new List<string> { "**Game:** " + Spieleliste.Anzeigename(exe) };
            zeilen.Add("**EXE:** " + Path.GetFileName(exe));
            zeilen.Add("**Works with coolboot:** " + (art == Meldeart.Laeuft ? "yes" : art == Meldeart.LaeuftNicht ? "no" : "not supported yet"));
            string ordner = Path.GetDirectoryName(exe);
            Modus modus = Kern.ModusVon(ordner);
            if (modus == Modus.Fenster || modus == Modus.Vollbild) zeilen.Add("**Shown as:** " + (modus == Modus.Fenster ? "window" : "borderless"));
            zeilen.Add("**Technology:** " + Erkennung.Technik(Path.Combine(ordner, Kern.EingerichtetFuer(ordner) ?? Path.GetFileName(exe))));
            zeilen.Add("**coolboot:** " + Assembly.GetExecutingAssembly().GetName().Version.ToString(3));
            zeilen.Add("**Windows:** " + Environment.OSVersion.Version.ToString(3));
            zeilen.Add("");
            zeilen.Add(art == Meldeart.LaeuftNicht ? "**What happens?**" : "**Anything else we should know?** (optional)");
            zeilen.Add("");
            return string.Join("\n", zeilen.ToArray());
        }
    }
}
