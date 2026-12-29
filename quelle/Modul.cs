using System;
using System.Collections.Generic;
using System.IO;
using System.Reflection;
using System.Text;
using System.Text.RegularExpressions;

namespace DxwndAlternative
{
    public class Modulschalter
    {
        public string Name;
        readonly Dictionary<string, string> texte = new Dictionary<string, string>();

        internal void Setzen(string was, string text) { texte[was] = text; }

        string Lesen(string was)
        {
            string text;
            return texte.TryGetValue(was + (Sprache.Deutsch ? ".de" : ".en"), out text) && text != "" ? text : null;
        }

        public string Text { get { return Lesen("text"); } }
        public string Zusatz { get { return Lesen("zusatz"); } }
        public string Hilfe { get { return Lesen("hilfe"); } }

        internal bool Vollstaendig
        {
            get
            {
                foreach (string was in new[] { "text", "zusatz", "hilfe" })
                    if (texte.ContainsKey(was + ".de") != texte.ContainsKey(was + ".en")) return false;
                return texte.ContainsKey("text.de");
            }
        }
    }

    public class Modul
    {
        const int Format = 1;

        public int Fassung;
        public bool Ungetestet;
        public string Name = "", Steam = "", Exe = "";
        public readonly List<string> Dateien = new List<string>(), Beweise = new List<string>();
        public readonly List<Modulschalter> Schalter = new List<Modulschalter>();
        readonly List<string> behobenDeutsch = new List<string>(), behobenEnglisch = new List<string>(), neuDeutsch = new List<string>(), neuEnglisch = new List<string>(), tippsDeutsch = new List<string>(), tippsEnglisch = new List<string>();

        public string[] Behoben { get { return Liste(behobenDeutsch, behobenEnglisch); } }
        public string[] Neu { get { return Liste(neuDeutsch, neuEnglisch); } }

        static string[] Liste(List<string> deutsch, List<string> englisch)
        {
            return deutsch.Count != englisch.Count ? new string[0] : (Sprache.Deutsch ? deutsch : englisch).ToArray();
        }

        public string[] Tipps { get { return Liste(tippsDeutsch, tippsEnglisch); } }

        public static Modul Lesen(string text)
        {
            var modul = new Modul();
            Modulschalter schalter = null;
            int format = 0;
            foreach (string roh in text.TrimStart('\uFEFF').Split('\n'))
            {
                string zeile = roh.Trim();
                Match kopf = Regex.Match(zeile, @"^\[(\w+) (\w+)\]$");
                if (kopf.Success)
                {
                    schalter = new Modulschalter { Name = kopf.Groups[2].Value };
                    if (kopf.Groups[1].Value == "schalter") modul.Schalter.Add(schalter);
                    continue;
                }
                int gleich = zeile.IndexOf('=');
                if (gleich < 1) continue;
                string was = zeile.Substring(0, gleich), wert = zeile.Substring(gleich + 1);
                if (schalter != null) { schalter.Setzen(was, wert); continue; }
                switch (was)
                {
                    case "format": int.TryParse(wert, out format); break;
                    case "fassung": int.TryParse(wert, out modul.Fassung); break;
                    case "ungetestet": modul.Ungetestet = wert == "1"; break;
                    case "name": modul.Name = wert; break;
                    case "steam": modul.Steam = wert; break;
                    case "exe": modul.Exe = wert; break;
                    case "datei": modul.Dateien.Add(wert); break;
                    case "beweis": modul.Beweise.Add(wert); break;
                    case "hinweis.de": modul.tippsDeutsch.Add(wert); break;
                    case "hinweis.en": modul.tippsEnglisch.Add(wert); break;
                    case "behoben.de": modul.behobenDeutsch.Add(wert); break;
                    case "behoben.en": modul.behobenEnglisch.Add(wert); break;
                    case "neu.de": modul.neuDeutsch.Add(wert); break;
                    case "neu.en": modul.neuEnglisch.Add(wert); break;
                }
            }
            if (format != Format || modul.Fassung < 1 || !Regex.IsMatch(modul.Steam, @"^[0-9]{1,10}\z") || !Regex.IsMatch(modul.Exe, @"^[^\\/:*?""<>|]+\.exe\z", RegexOptions.IgnoreCase)) return null;
            foreach (List<string> liste in new[] { modul.Dateien, modul.Beweise })
                if (!liste.TrueForAll(d => Regex.IsMatch(d, @"^(\.\.\\)?(?!\.\.)[^\\/:*?""<>|]+(\\(?!\.\.)[^\\/:*?""<>|]+)*\z"))) return null;
            modul.Schalter.RemoveAll(s => Array.IndexOf(Kern.Schalternamen, s.Name) < 0 || !s.Vollstaendig);
            return modul;
        }

        public bool Passt(string ordner)
        {
            return File.Exists(Path.Combine(ordner, Exe)) && AlleDa(ordner, Dateien);
        }

        public bool VonSteam(string ordner)
        {
            return Passt(ordner) && AlleDa(ordner, Beweise) && DxwndAlternative.Steam.Nachgewiesen(Path.Combine(ordner, Exe), Steam);
        }

        static bool AlleDa(string ordner, List<string> dateien)
        {
            return dateien.TrueForAll(d => File.Exists(Path.Combine(ordner, d)));
        }
    }

    public static class Module
    {
        const int Groesste = 64 * 1024;
        static readonly Encoding Utf8 = new UTF8Encoding(false);
        static List<Modul> eingebaute;

        public static Func<string, byte[]> Abruf;

        public static string Ablage;

        public static List<Modul> Eingebaute
        {
            get
            {
                if (eingebaute != null) return eingebaute;
                var alle = new List<Modul>();
                Assembly programm = Assembly.GetExecutingAssembly();
                foreach (string name in programm.GetManifestResourceNames())
                    if (Regex.IsMatch(name, @"^[0-9]+\.txt\z"))
                        using (var leser = new StreamReader(programm.GetManifestResourceStream(name), Utf8))
                        {
                            Modul modul = Modul.Lesen(leser.ReadToEnd());
                            if (modul != null) alle.Add(modul);
                        }
                return eingebaute = alle;
            }
        }

        public static Stream Cover(string exe)
        {
            Modul modul = Zu(Path.GetDirectoryName(exe));
            foreach (string nummer in new[] { EchoPatch.Nummer(exe) ?? (modul != null ? modul.Steam : null), Steam.NummerZu(exe) })
            {
                Stream bild = nummer == null ? null : CoverZuNummer(nummer);
                if (bild != null) return bild;
            }
            return null;
        }

        public static Stream CoverZuNummer(string nummer)
        {
            return Assembly.GetExecutingAssembly().GetManifestResourceStream(nummer + ".jpg");
        }

        public static string Name(string nummer)
        {
            Modul modul = Eingebaute.Find(m => m.Steam == nummer);
            return modul == null || modul.Name == "" ? null : modul.Name;
        }

        static readonly string[] OhneModul = { "55150" };

        public static readonly bool Alle = false;

        public static bool Erlaubt(string exe)
        {
            string ordner = Path.GetDirectoryName(exe);
            Modul modul = Zu(ordner);
            return Alle || (modul != null ? !modul.Ungetestet : File.Exists(Path.Combine(ordner, "SpaceMarine.exe")));
        }

        public static List<string> Nummern
        {
            get
            {
                List<string> alle = Eingebaute.FindAll(m => Alle || !m.Ungetestet).ConvertAll(m => m.Steam);
                alle.AddRange(OhneModul);
                return alle;
            }
        }

        public static Modul Zu(string ordner)
        {
            Modul eigenes = Eingebaute.Find(m => m.Passt(ordner)), geholtes = Geholtes(ordner);
            return geholtes != null && (eigenes == null || geholtes.Fassung > eigenes.Fassung) ? geholtes : eigenes;
        }

        public static bool Angeboten(string ordner, string schalter)
        {
            Modul modul = Zu(ordner);
            return modul != null && modul.Schalter.Exists(s => s.Name == schalter);
        }

        static Modul Geholtes(string ordner)
        {
            if (Ablage == null || !Directory.Exists(Ablage)) return null;
            string nummer = Steam.NummerZu(Path.Combine(ordner, "x"));
            if (nummer == null) return null;
            try
            {
                string datei = Path.Combine(Ablage, nummer + ".txt");
                Modul modul = File.Exists(datei) ? Modul.Lesen(File.ReadAllText(datei, Utf8)) : null;
                return modul != null && modul.Steam == nummer && modul.VonSteam(ordner) ? modul : null;
            }
            catch (IOException) { return null; }
            catch (UnauthorizedAccessException) { return null; }
        }

        public static bool Holen(string exe)
        {
            if (Abruf == null || Ablage == null) return false;
            string ordner = Path.GetDirectoryName(exe), nummer = Steam.NummerZu(exe);
            if (nummer == null || !Steam.Nachgewiesen(exe, nummer)) return false;

            byte[] inhalt = Abruf(Rueckmeldung.Modul(nummer));
            if (inhalt == null || inhalt.Length > Groesste) return false;
            Modul neu = Modul.Lesen(Utf8.GetString(inhalt)), da = Zu(ordner);
            if (neu == null || neu.Steam != nummer || !neu.VonSteam(ordner) || (da != null && neu.Fassung <= da.Fassung)) return false;
            try
            {
                Directory.CreateDirectory(Ablage);
                string ziel = Path.Combine(Ablage, nummer + ".txt"), halb = ziel + ".neu";
                File.WriteAllBytes(halb, inhalt);
                if (File.Exists(ziel)) File.Replace(halb, ziel, null);
                else File.Move(halb, ziel);
                return true;
            }
            catch (IOException) { return false; }
            catch (UnauthorizedAccessException) { return false; }
        }
    }
}
