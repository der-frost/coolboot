using System;
using System.Collections;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Security.Cryptography;
using System.Text;
using System.Web.Script.Serialization;

namespace DxwndAlternative
{
    public static class Heroic
    {
        public static string Ordner;

        public static CultureInfo Kultur = CultureInfo.CurrentUICulture;

        const int Tiefe = 2, HoechstensOrdner = 500;

        public static string Echter
        {
            get { return Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ApplicationData), "heroic"); }
        }

        public static bool Da { get { return Ordner != null && Directory.Exists(Ordner); } }

        static string Epic { get { return Path.Combine(Ordner, "legendaryConfig", "legendary"); } }
        static string EpicListe { get { return Path.Combine(Epic, "installed.json"); } }
        static string GogListe { get { return Path.Combine(Ordner, "gog_store", "installed.json"); } }

        class Installation
        {
            public string App, Ort, Name, Start;
            public bool VonGog;
        }

        static readonly object schloss = new object();
        static string stand;
        static List<Fund> funde = new List<Fund>();

        public static List<Fund> Installiert(List<string> nummern, bool kurz)
        {
            lock (schloss)
            {
                if (!Da) return new List<Fund>();
                string jetzt = Stand(EpicListe) + "|" + Stand(GogListe) + "|" + string.Join(",", nummern.ToArray());
                if (kurz && jetzt == stand) return new List<Fund>(funde);
                List<Installation> alle;
                try { alle = Installationen(); }
                catch (IOException) { return new List<Fund>(funde); }
                catch (UnauthorizedAccessException) { return new List<Fund>(funde); }
                catch (ArgumentException) { return new List<Fund>(funde); }

                var neu = new List<Fund>();
                foreach (Installation eine in alle)
                    foreach (Fund fund in Funde(eine.Ort, nummern, "heroic", eine.Name, eine.Start))
                    {
                        fund.Epic = !eine.VonGog;
                        neu.Add(fund);
                    }
                stand = jetzt;
                funde = neu;
                return new List<Fund>(neu);
            }
        }

        static string Stand(string datei)
        {
            var angaben = new FileInfo(datei);
            return angaben.Exists ? angaben.LastWriteTimeUtc.Ticks + "," + angaben.Length : "-";
        }

        static List<Installation> Installationen()
        {
            var liste = new List<Installation>();
            var epic = Lesen(EpicListe) as Dictionary<string, object>;
            if (epic != null) foreach (KeyValuePair<string, object> eintrag in epic) Dazu(liste, eintrag.Key, eintrag.Value, false);
            foreach (object eintrag in Reihe(Teil(Lesen(GogListe), "installed"))) Dazu(liste, Teil(eintrag, "appName") as string, eintrag, true);
            return liste;
        }

        static void Dazu(List<Installation> liste, string app, object eintrag, bool vonGog)
        {
            string ort = Teil(eintrag, "install_path") as string;
            if (string.IsNullOrEmpty(app) || string.IsNullOrEmpty(ort) || true.Equals(Teil(eintrag, "is_dlc"))) return;
            ort = Ort(ort);
            if (ort != null && !liste.Exists(i => i.Ort.Equals(ort, StringComparison.OrdinalIgnoreCase))) liste.Add(new Installation { App = app, Ort = ort, VonGog = vonGog, Name = Teil(eintrag, "title") as string, Start = Teil(eintrag, "executable") as string });
        }

        internal static string Ort(string pfad)
        {
            try { pfad = Path.GetFullPath(pfad).TrimEnd('\\'); }
            catch (ArgumentException) { return null; }
            catch (NotSupportedException) { return null; }
            catch (PathTooLongException) { return null; }
            return pfad.Length > 3 && Directory.Exists(pfad) ? pfad : null;
        }

        internal static List<Fund> Funde(string ort, List<string> nummern, string quelle, string name, string start)
        {
            var liste = new List<Fund>();
            foreach (KeyValuePair<string, List<string>> spiel in Spiele(ort, nummern))
                liste.Add(new Fund { Nummer = spiel.Key, Ordner = ort, Name = Module.Name(spiel.Key), Exe = Passende(ort, spiel.Value), Quelle = quelle });
            if (!Module.Alle || liste.Count > 0 || string.IsNullOrEmpty(name)) return liste;
            Modul modul = Module.Eingebaute.Find(m => nummern.Contains(m.Steam) && (Schlicht(m.Name) == Schlicht(name) || Schlicht(m.Name) == Schlicht(name.Split(':')[0])));
            if (modul != null) liste.Add(new Fund { Nummer = modul.Steam, Ordner = ort, Name = modul.Name, Start = start, Quelle = quelle });
            return liste;
        }

        static string Schlicht(string name) { return System.Text.RegularExpressions.Regex.Replace(name.ToLowerInvariant(), "[^a-z0-9]", ""); }

        public static string ExeZu(Fund fund)
        {
            if (fund.Exe != null) return fund.Exe;
            string exe = null;
            if (!string.IsNullOrEmpty(fund.Start) && fund.Start.IndexOfAny(Path.GetInvalidPathChars()) < 0)
            {
                string start = Path.GetFullPath(Path.Combine(fund.Ordner, fund.Start.Replace('/', '\\').TrimStart('\\')));
                if (start.StartsWith(fund.Ordner + "\\", StringComparison.OrdinalIgnoreCase) && File.Exists(start) && Erkennung.IstWindowsProgramm(start) && Erkennung.OrdnerErkennbar(start)) exe = start;
            }
            if (exe == null)
            {
                var orte = new List<string>(Directory.GetDirectories(fund.Ordner));
                CultureInfo sprache = Neutral;
                var reihe = orte.FindAll(o => Heisst(Path.GetFileName(o), sprache.EnglishName, sprache.NativeName));
                reihe.AddRange(orte.FindAll(o => Heisst(Path.GetFileName(o), "English")));
                reihe.Add(fund.Ordner);
                foreach (string ort in reihe) if ((exe = Erkennung.WahrscheinlichsteExe(ort, true)) != null) break;
            }
            if (exe == null) exe = Erkennung.WahrscheinlichsteExe(fund.Ordner, false);
            if (exe == null) throw new NichtGefunden(Sprache.T("Das Spiel wurde gefunden, aber darin keine EXE-Datei:\n", "The game was found, but there is no EXE file in it:\n") + fund.Ordner);
            return Fallout2.EchteExe(Direct3D8.EchteExe(exe));
        }

        static CultureInfo Neutral { get { return Kultur.IsNeutralCulture || Kultur.Parent == CultureInfo.InvariantCulture ? Kultur : Kultur.Parent; } }

        public static string NameZu(string datei)
        {
            if (!Da) return null;
            try
            {
                Installation eine = Installationen().Find(i => datei.StartsWith(i.Ort + "\\", StringComparison.OrdinalIgnoreCase));
                return eine == null || string.IsNullOrEmpty(eine.Name) ? null : eine.Name;
            }
            catch (IOException) { return null; }
            catch (UnauthorizedAccessException) { return null; }
            catch (ArgumentException) { return null; }
        }

        static Dictionary<string, List<string>> Spiele(string ort, List<string> nummern)
        {
            var treffer = new Dictionary<string, List<string>>();
            List<Modul> module = Module.Eingebaute.FindAll(m => nummern.Contains(m.Steam));
            foreach (string ordner in Unterordner(ort))
            {
                string[] exen;
                try { exen = Directory.GetFiles(ordner, "*.exe"); }
                catch (IOException) { continue; }
                catch (UnauthorizedAccessException) { continue; }
                foreach (string exe in exen)
                    foreach (Modul modul in module)
                    {
                        if (!modul.Exe.Equals(Path.GetFileName(exe), StringComparison.OrdinalIgnoreCase) || !modul.Passt(ordner)) continue;
                        if (!treffer.ContainsKey(modul.Steam)) treffer[modul.Steam] = new List<string>();
                        treffer[modul.Steam].Add(exe);
                    }
            }
            return treffer;
        }

        static List<string> Unterordner(string ort)
        {
            var alle = new List<string> { ort };
            int anfang = 0;
            for (int tiefe = 0; tiefe < Tiefe; tiefe++)
            {
                int ende = alle.Count;
                for (; anfang < ende; anfang++)
                    try
                    {
                        foreach (string ordner in Directory.GetDirectories(alle[anfang]))
                        {
                            if ((File.GetAttributes(ordner) & FileAttributes.ReparsePoint) == 0) alle.Add(ordner);
                            if (alle.Count >= HoechstensOrdner) return alle;
                        }
                    }
                    catch (IOException) { }
                    catch (UnauthorizedAccessException) { }
            }
            return alle;
        }

        static string Passende(string ort, List<string> exen)
        {
            CultureInfo sprache = Neutral;
            string beste = exen[0];
            int hoechste = -1;
            foreach (string exe in exen)
            {
                string ordner = Path.GetDirectoryName(exe), teil = ordner.Substring(ort.Length);
                int punkte = Eingerichtet(ordner) ? 3 : Heisst(teil, sprache.EnglishName, sprache.NativeName) ? 2 : Heisst(teil, "English") ? 1 : 0;
                if (punkte > hoechste) { hoechste = punkte; beste = exe; }
            }
            return beste;
        }

        static bool Eingerichtet(string ordner)
        {
            try { return Kern.EingerichtetFuer(ordner) != null; }
            catch (IOException) { return false; }
            catch (UnauthorizedAccessException) { return false; }
        }

        static bool Heisst(string teil, params string[] namen)
        {
            return Array.Exists(namen, n => teil.IndexOf(n, StringComparison.OrdinalIgnoreCase) >= 0);
        }

        public static string CoverZu(string datei)
        {
            if (!Da) return null;
            try
            {
                Installation eine = Installationen().Find(i => datei.StartsWith(i.Ort + "\\", StringComparison.OrdinalIgnoreCase));
                if (eine == null) return null;
                foreach (string adresse in eine.VonGog ? AdressenGog(eine.App) : AdressenEpic(eine.App))
                {
                    string bild = Path.Combine(Ordner, "images-cache", Pruefsumme(adresse));
                    if (File.Exists(bild) && new FileInfo(bild).Length > 0) return bild;
                }
            }
            catch (IOException) { }
            catch (UnauthorizedAccessException) { }
            catch (ArgumentException) { }
            return null;
        }

        static List<string> AdressenEpic(string app)
        {
            var adressen = new List<string>();
            if (app.IndexOfAny(Path.GetInvalidFileNameChars()) >= 0) return adressen;
            var bilder = Reihe(Teil(Teil(Lesen(Path.Combine(Epic, "metadata", app + ".json")), "metadata"), "keyImages"));
            foreach (string art in new[] { "DieselGameBoxTall", "OfferImageTall", "DieselStoreFrontTall" })
                foreach (object bild in bilder)
                {
                    string adresse = Teil(bild, "url") as string;
                    if (art != Teil(bild, "type") as string || string.IsNullOrEmpty(adresse)) continue;
                    adressen.Add(adresse + "?h=400&resize=1&w=300");
                    adressen.Add(adresse);
                }
            return adressen;
        }

        static List<string> AdressenGog(string app)
        {
            var adressen = new List<string>();
            foreach (object spiel in Reihe(Teil(Lesen(Path.Combine(Ordner, "store_cache", "gog_library.json")), "games")))
            {
                string adresse = Teil(spiel, "art_square") as string;
                if (app == Teil(spiel, "app_name") as string && !string.IsNullOrEmpty(adresse)) adressen.Add(adresse);
            }
            return adressen;
        }

        static string Pruefsumme(string text)
        {
            using (var sha = SHA256.Create())
                return BitConverter.ToString(sha.ComputeHash(Encoding.UTF8.GetBytes(text))).Replace("-", "").ToLowerInvariant();
        }

        static object Lesen(string datei)
        {
            if (!File.Exists(datei)) return null;
            using (var quelle = new FileStream(datei, FileMode.Open, FileAccess.Read, FileShare.ReadWrite | FileShare.Delete))
            using (var leser = new StreamReader(quelle, Encoding.UTF8))
                try { return new JavaScriptSerializer { MaxJsonLength = int.MaxValue }.DeserializeObject(leser.ReadToEnd()); }
                catch (InvalidOperationException fehler) { throw new ArgumentException(fehler.Message); }
        }

        static object Teil(object von, string name)
        {
            var angaben = von as Dictionary<string, object>;
            object wert;
            return angaben != null && angaben.TryGetValue(name, out wert) ? wert : null;
        }

        static IEnumerable Reihe(object was) { return was as object[] ?? new object[0]; }
    }
}
