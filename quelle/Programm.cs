using System;
using System.Collections.Generic;
using System.IO;
using System.Reflection;
using System.Runtime.InteropServices;
using System.Security.Principal;
using System.Text;
using System.Threading;
using System.Windows.Forms;

[assembly: AssemblyTitle("coolboot")]
[assembly: AssemblyDescription("Alte Vollbildspiele im Fenster")]
[assembly: AssemblyVersion("0.17.0.0")]

namespace DxwndAlternative
{
    static class Programm
    {
        public const string Titel = "coolboot";

        const string EinrichtenAngabe = "/einrichten:";
        const string EntfernenAngabe = "/entfernen";
        public const string RechteWeg = "/administrator:weg", RechteZurueck = "/administrator:zurueck";
        public const string PatchLaden = "/echopatch:laden", PatchWeg = "/echopatch:weg";
        const string PruefungAngabe = "/pruefung:", SteamAngabe = "/steam:", HeroicAngabe = "/heroic:", GogAngabe = "/gog:", RechteAngabe = "/rechte:";
        const string SpracheAngabe = "/sprache:";

        public static string Misslungen { get { return Sprache.T("Das hat nicht geklappt.\n\n", "That didn't work.\n\n"); } }

        [DllImport("user32")] static extern bool AllowSetForegroundWindow(int prozess);

        [STAThread]
        static int Main(string[] args)
        {
            if (args.Length > 0 && args[0].StartsWith(SpracheAngabe, StringComparison.Ordinal))
            {
                Sprache.Deutsch = args[0] == SpracheAngabe + "de";
                args = new List<string>(args).GetRange(1, args.Length - 1).ToArray();
            }
            Application.EnableVisualStyles();
            Application.SetCompatibleTextRenderingDefault(false);
            Dunkel.Anschalten();
            Application.ThreadException += delegate(object sender, ThreadExceptionEventArgs e) { Melden(Form.ActiveForm, Misslungen + e.Exception.Message); };
            try
            {
                var kern = Kern.AusProgramm();
                if (args.Length > 1 && IstAdministrator()) AllowSetForegroundWindow(-1);

                Modus modus;
                string schalter;
                bool an;
                if (args.Length == 2 && AusAngabe(args[0], out modus, out schalter, out an))
                {
                    Ergebnis ergebnis = Aendern(kern, args[1], modus, schalter, an);
                    if (ergebnis.Ausgang != Ausgang.Abgelehnt) return 0;
                    Melden(null, ergebnis.Text);
                    return 1;
                }

                if (args.Length == 2 && (args[0] == PatchLaden || args[0] == PatchWeg))
                {
                    string ordner = Path.GetDirectoryName(Path.GetFullPath(args[1]));
                    if (!EchoPatch.Gilt(ordner)) return 1;
                    Ergebnis ergebnis;
                    if (args[0] == PatchWeg) ergebnis = EchoPatch.Entfernen(ordner);
                    else
                    {
                        Patchfassung neu = EchoPatch.Neueste(ordner);
                        ergebnis = Kern.PatchEinbauen(ordner, EchoPatch.Laden(neu), neu);
                        if (ergebnis.Ausgang != Ausgang.Abgelehnt && EchoPatch.Neben(ordner) && Kern.ModusVon(ordner) == Modus.Ohne) ergebnis = kern.Einrichten(args[1], Modus.Ohne);
                    }
                    if (ergebnis.Ausgang != Ausgang.Abgelehnt) return 0;
                    Melden(null, ergebnis.Text);
                    return 1;
                }

                if ((args.Length == 2 && args[0] == RechteWeg) || (args.Length == 3 && args[0] == RechteZurueck))
                {
                    Rechte.AusWindows();
                    if (args[0] == RechteWeg) Rechte.Weg(args[1], false);
                    else Rechte.Zurueck(args[1], args[2], false);
                    return 0;
                }

                var dateien = new List<string>(args);
                bool pruefung = dateien.Count > 0 && dateien[0].StartsWith(PruefungAngabe, StringComparison.Ordinal);
                string liste = pruefung ? dateien[0].Substring(PruefungAngabe.Length) : Spieleliste.Standard;
                if (pruefung) dateien.RemoveAt(0);
                else
                {
                    Hauptfenster.Steamordner = () => Steam.Ordner("");
                    Heroic.Ordner = Heroic.Echter;
                    Gog.Eingetragene = Gog.AusWindows;
                    Gog.Bilder = Gog.EchteBilder;
                    Rechte.AusWindows();
                }
                if (pruefung && dateien.Count > 0 && dateien[0].StartsWith(SteamAngabe, StringComparison.Ordinal))
                {
                    string steam = dateien[0].Substring(SteamAngabe.Length);
                    dateien.RemoveAt(0);
                    Hauptfenster.Steamordner = () => new List<string> { steam };
                }
                if (pruefung && dateien.Count > 0 && dateien[0].StartsWith(HeroicAngabe, StringComparison.Ordinal))
                {
                    Heroic.Ordner = dateien[0].Substring(HeroicAngabe.Length);
                    dateien.RemoveAt(0);
                }
                if (pruefung && dateien.Count > 0 && dateien[0].StartsWith(GogAngabe, StringComparison.Ordinal))
                {
                    string gog = dateien[0].Substring(GogAngabe.Length);
                    dateien.RemoveAt(0);
                    Gog.Bilder = Path.Combine(gog, "webcache");
                    Gog.Eingetragene = () => new List<string>(File.ReadAllLines(Path.Combine(gog, "spiele.txt"))).ConvertAll(z => new KeyValuePair<string, string>(z.Split('\t')[0], z.Split('\t')[1]));
                }
                if (pruefung && dateien.Count > 0 && dateien[0].StartsWith(RechteAngabe, StringComparison.Ordinal))
                {
                    string ersatz = dateien[0].Substring(RechteAngabe.Length);
                    dateien.RemoveAt(0);
                    Rechte.Direkt = true;
                    Func<int, string> wo = teil => teil == 2 ? ersatz + ".nutzer" : ersatz;
                    Rechte.Lesen = (teil, exe) => teil != 1 && File.Exists(wo(teil)) ? File.ReadAllText(wo(teil)) : null;
                    Rechte.Schreiben = delegate(int teil, string exe, string inhalt) { if (inhalt == null) File.Delete(wo(teil)); else File.WriteAllText(wo(teil), inhalt); };
                }
                DunklesFenster.OhneFokus = pruefung;
                Application.Run(new Hauptfenster(kern, new Spieleliste(liste), dateien));
                return 0;
            }
            catch (Exception fehler)
            {
                Melden(null, Misslungen + fehler.Message);
                return 1;
            }
        }

        public static Ergebnis Aendern(Kern kern, string exe, Modus modus, string schalter, bool an)
        {
            return modus == Modus.Keiner ? kern.Entfernen(exe) : kern.Einrichten(exe, modus, schalter, an);
        }

        public static string AlsAngabe(string exe, Modus modus, string schalter, bool an)
        {
            string angabe = EinrichtenAngabe + modus + (schalter == null ? "" : "," + schalter + (an ? "=J" : "=N"));
            return (modus == Modus.Keiner ? EntfernenAngabe : angabe) + " \"" + exe + "\"";
        }

        public static bool AusAngabe(string angabe, out Modus modus, out string schalter, out bool an)
        {
            modus = Modus.Keiner;
            schalter = null;
            an = false;
            if (angabe == EntfernenAngabe) return true;
            if (!angabe.StartsWith(EinrichtenAngabe, StringComparison.Ordinal)) return false;
            string[] teile = angabe.Substring(EinrichtenAngabe.Length).Split(',');
            if (teile.Length > 2 || !Enum.TryParse(teile[0], out modus) || modus == Modus.Keiner) return false;
            if (teile.Length == 1) return true;
            an = teile[1].EndsWith("=J", StringComparison.Ordinal);
            schalter = Array.Find(Kern.Schalternamen, name => teile[1] == name + "=J" || teile[1] == name + "=N");
            return schalter != null;
        }

        public static Func<IWin32Window, string, MessageBoxButtons, DialogResult> Meldung = Meldungsfenster.Zeigen;

        public static void Melden(IWin32Window fenster, string text)
        {
            Meldung(fenster, text, MessageBoxButtons.OK);
        }

        public static System.Drawing.Icon Symbol()
        {
            return new System.Drawing.Icon(new MemoryStream(Ressource("coolboot.ico")));
        }

        public static byte[] Ressource(string name)
        {
            using (Stream quelle = Assembly.GetExecutingAssembly().GetManifestResourceStream(name))
            using (var ziel = new MemoryStream())
            {
                quelle.CopyTo(ziel);
                return ziel.ToArray();
            }
        }

        public static bool IstAdministrator()
        {
            using (WindowsIdentity ich = WindowsIdentity.GetCurrent())
                return new WindowsPrincipal(ich).IsInRole(WindowsBuiltInRole.Administrator);
        }

        public static Eintrag EchtesZiel(string pfad)
        {
            Eintrag ziel = Ziel(pfad);
            ziel.Exe = Fallout2.EchteExe(Direct3D8.EchteExe(ziel.Exe));
            return ziel;
        }

        static Eintrag Ziel(string pfad)
        {
            string text = pfad;
            if (Path.GetExtension(pfad).Equals(".lnk", StringComparison.OrdinalIgnoreCase))
            {
                Eintrag ziel = ZielDerVerknuepfung(pfad);
                text = ziel.Angaben;
                if (Steam.Nummer(text) == null)
                {
                    if (ziel.Exe == "") throw new NichtGefunden(Sprache.T("Diese Verknüpfung führt zu keiner Datei. Zieh die EXE-Datei des Spiels rein.",
                        "This shortcut doesn't lead to a file. Drag the game's EXE file in here."));
                    return ziel;
                }
            }
            else if (Path.GetExtension(pfad).Equals(".url", StringComparison.OrdinalIgnoreCase)) text = File.ReadAllText(pfad, Encoding.Default);
            else if (Steam.Nummer(pfad) == null) return new Eintrag { Exe = pfad };
            return new Eintrag { Exe = Steam.Exe(text, Steam.Ordner(text)) };
        }

        static Eintrag ZielDerVerknuepfung(string lnk)
        {
            Type typ = Type.GetTypeFromProgID("WScript.Shell");
            object shell = Activator.CreateInstance(typ);
            object verknuepfung = typ.InvokeMember("CreateShortcut", BindingFlags.InvokeMethod, null, shell, new object[] { lnk });
            Func<string, string> lesen = delegate(string was)
            {
                return (string)verknuepfung.GetType().InvokeMember(was, BindingFlags.GetProperty, null, verknuepfung, null) ?? "";
            };
            return new Eintrag
            {
                Exe = lesen("TargetPath"), Angaben = lesen("Arguments").Trim(),
                Startordner = Environment.ExpandEnvironmentVariables(lesen("WorkingDirectory"))
            };
        }
    }
}
