using System;
using System.Collections;
using System.Collections.Generic;
using System.IO;
using System.IO.Compression;
using System.Net;
using System.Security.Cryptography;
using System.Text;
using System.Text.RegularExpressions;
using System.Web.Script.Serialization;

namespace DxwndAlternative
{
    public class Patchfassung
    {
        public string Name, Adresse, Pruefsumme, Titel;
        public long Groesse;
        public Patchfassung Dazu;
        public byte[] Inhalt;
    }

    public static class EchoPatch
    {
        class Art
        {
            public string Titel, Seite, Auskunft, Paket, Downloads, Merkdatei, Hauptdatei;
            public string Einstellungen;
            public string Beweis;
            public string Schalter;
            public string Selbst;
            public bool MitUns;
            public bool NachDatum;
            public Teil[] Teile;

            public string Muster, Sprachmuster;
            public bool SchalterBleiben;
            public string Daten;
            public string GleicheExe;
            public string[] Weg = new string[0];
            public string[] Auslassen = new string[0], Inis = new string[0];
            public string[][] Woanders = new string[0][];
        }

        const int GroessteZip = 128 * 1024 * 1024, GroessterInhalt = 256 * 1024 * 1024;
        static readonly Encoding Utf8 = new UTF8Encoding(false), Bytes = Encoding.GetEncoding(28591);

        class Teil { public string Ordner, Exe, Nummer, Name; }

        static readonly Art[] Arten =
        {
            new Art
            {
                Titel = "EchoPatch", Seite = "https://github.com/Wemino/EchoPatch", Auskunft = "https://api.github.com/repos/Wemino/EchoPatch/releases/latest",
                Paket = "EchoPatch.zip", Downloads = "https://github.com/Wemino/EchoPatch/releases/download/",
                Merkdatei = "coldboot_echopatch.txt", Hauptdatei = "dinput8.dll", Einstellungen = "EchoPatch.ini", Schalter = "ANZEIGEN",
                Teile = new[]
                {
                    new Teil { Ordner = "", Exe = "FEAR.exe", Nummer = "21090", Name = "F.E.A.R." },
                    new Teil { Ordner = "FEARXP", Exe = "FEARXP.exe", Nummer = "21110", Name = "F.E.A.R. Extraction Point" },
                    new Teil { Ordner = "FEARXP2", Exe = "FEARXP2.exe", Nummer = "21120", Name = "F.E.A.R. Perseus Mandate" },
                }
            },
            new Art
            {
                Titel = "Fusion Fix", Seite = "https://github.com/ThirteenAG/WidescreenFixesPack/releases/tag/mafia",
                Auskunft = "https://api.github.com/repos/ThirteenAG/WidescreenFixesPack/releases/tags/mafia",
                Paket = "Mafia.FusionFix.zip", Downloads = "https://github.com/ThirteenAG/WidescreenFixesPack/releases/download/mafia/",
                Merkdatei = "coldboot_fusionfix.txt", Hauptdatei = "d3d8.dll", Beweis = "LS3DF.dll", Schalter = "SICHTWEITE",
                Selbst = @"scripts\Mafia.FusionFix.cfg", NachDatum = true, MitUns = true,
                Teile = new[] { new Teil { Ordner = "", Exe = "Game.exe", Nummer = "40990", Name = "Mafia" } }
            },
            new Art
            {
                Titel = "Unofficial Patch", Seite = "https://github.com/BGforgeNet/Fallout2_Unofficial_Patch",
                Auskunft = "https://api.github.com/repos/BGforgeNet/Fallout2_Unofficial_Patch/releases/latest",
                Muster = @"^upu_v[0-9][0-9.]*\.zip\z", Sprachmuster = @"^upu_v[0-9][0-9.]*_translations\.zip\z",
                Downloads = "https://github.com/BGforgeNet/Fallout2_Unofficial_Patch/releases/download/",
                Merkdatei = "coolboot_unofficial_patch.txt", Hauptdatei = @"mods\upu.dat", Beweis = "f2_res.dll", Schalter = "ANZEIGEN",
                MitUns = true, SchalterBleiben = true, Daten = "data", GleicheExe = "fallout2.exe",
                Weg = new[] { "patch000.dat", "f2_res.dat" },
                Auslassen = new[] { "upu-install.bat", "upu-install.command", "upu-install.sh" },
                Inis = new[] { "ddraw.ini", "f2_res.ini", @"mods\upu.ini", @"mods\sfall-mods.ini", @"mods\AmmoGlovz.ini", @"mods\AmmoYAAM.ini" },
                Woanders = new[] { new[] { "mods_order.txt", Reihenfolge }, new[] { "gl_ammomod.int", @"data\scripts\gl_ammomod.int" } },
                Teile = new[] { new Teil { Ordner = "", Exe = "fallout2HR.exe", Nummer = "38410", Name = "Fallout 2" } }
            },
        };

        const string Reihenfolge = @"mods\mods_order.txt", MitPatch = "_unofficial_patch", OhnePatch = "_original", Keiner = "-";

        public static string Haupt(string ordner)
        {
            Art art;
            return Haupt(ordner, out art);
        }

        static string Haupt(string ordner, out Art welche)
        {
            foreach (Art art in Arten)
            {
                welche = art;
                foreach (Teil teil in art.Teile)
                {
                    if (!File.Exists(Path.Combine(ordner, teil.Exe)) || (art.Beweis != null && !File.Exists(Path.Combine(ordner, art.Beweis)))) continue;
                    if (teil.Ordner == "") return ordner;
                    if (!Path.GetFileName(ordner).Equals(teil.Ordner, StringComparison.OrdinalIgnoreCase)) continue;
                    string oben = Path.GetDirectoryName(ordner);
                    if (oben != null && File.Exists(Path.Combine(oben, art.Teile[0].Exe))) return oben;
                }
            }
            welche = null;
            return null;
        }

        static Art Welche(string ordner)
        {
            Art art;
            Haupt(ordner, out art);
            return art;
        }

        public static string Titel(string ordner)
        {
            Art art = Welche(ordner);
            return art == null ? null : art.Titel;
        }

        public static string Seite(string ordner) { return Welche(ordner).Seite; }

        public static string Schalter(string ordner) { return Welche(ordner).Schalter; }

        public static bool Gilt(string ordner) { return Haupt(ordner) != null; }

        public static bool SchalterBleiben(string ordner)
        {
            Art art = Welche(ordner);
            return art != null && art.SchalterBleiben;
        }

        static Teil Zu(string exe)
        {
            Art art = Welche(Path.GetDirectoryName(exe));
            return art == null ? null : Array.Find(art.Teile, t => t.Exe.Equals(Path.GetFileName(exe), StringComparison.OrdinalIgnoreCase));
        }

        public static string Nummer(string exe)
        {
            Teil teil = Zu(exe);
            return teil == null ? null : teil.Nummer;
        }

        public static string Name(string exe)
        {
            Teil teil = Zu(exe);
            return teil == null ? null : teil.Name;
        }

        public static string ExeZu(string spielordner, string nummer)
        {
            Teil teil = null;
            foreach (Art art in Arten) teil = teil ?? Array.Find(art.Teile, t => t.Nummer == nummer);
            if (teil == null) return null;
            string exe = Path.Combine(spielordner, teil.Ordner, teil.Exe);
            return File.Exists(exe) ? exe : null;
        }

        public static Func<string, int, byte[]> Abruf = AusDemNetz;

        public static int Geladen;

        static byte[] AusDemNetz(string adresse, int hoechstens)
        {
            ServicePointManager.SecurityProtocol |= (SecurityProtocolType)3072;
            var anfrage = (HttpWebRequest)WebRequest.Create(adresse);
            anfrage.UserAgent = "Mozilla/5.0";
            anfrage.Timeout = anfrage.ReadWriteTimeout = 30000;
            using (WebResponse antwort = anfrage.GetResponse())
            using (Stream quelle = antwort.GetResponseStream())
            using (var ziel = new MemoryStream())
            {
                if (antwort.ResponseUri.Scheme != Uri.UriSchemeHttps) throw new InvalidDataException(Unerwartet);
                var puffer = new byte[65536];
                for (int n; (n = quelle.Read(puffer, 0, puffer.Length)) > 0; )
                {
                    if (ziel.Length + n > hoechstens) throw new InvalidDataException(Unerwartet);
                    ziel.Write(puffer, 0, n);
                    System.Threading.Interlocked.Add(ref Geladen, n);
                }
                return ziel.ToArray();
            }
        }

        static string Unerwartet
        {
            get { return Sprache.T("Die Antwort von GitHub sieht anders aus als erwartet. Es wurde nichts verändert.", "The answer from GitHub isn't what was expected. Nothing was changed."); }
        }

        static InvalidDataException Unbekannt(Art art)
        {
            return new InvalidDataException(Sprache.T("Die neueste Fassung von " + art.Titel + " sieht anders aus als erwartet. Es wurde nichts verändert.",
                "The latest version of " + art.Titel + " isn't what was expected. Nothing was changed."));
        }

        public static Patchfassung Neueste() { return Neueste(Arten[0], null); }

        public static Patchfassung Neueste(string ordner) { return Neueste(Welche(ordner), Haupt(ordner)); }

        static Patchfassung Neueste(Art art, string haupt)
        {
            Dictionary<string, object> antwort;
            try { antwort = new JavaScriptSerializer().DeserializeObject(Utf8.GetString(Abruf(art.Auskunft, 1024 * 1024))) as Dictionary<string, object>; }
            catch (ArgumentException) { throw Unbekannt(art); }
            object dateien = null;
            if (antwort == null || !antwort.TryGetValue("assets", out dateien) || !(dateien is IEnumerable)) throw Unbekannt(art);
            Patchfassung paket = Finden(art, antwort, (IEnumerable)dateien, art.Muster ?? "^" + Regex.Escape(art.Paket) + @"\z");
            if (paket == null) throw Unbekannt(art);
            if (art.Sprachmuster != null && Spielsprache(haupt) != "") paket.Dazu = Finden(art, antwort, (IEnumerable)dateien, art.Sprachmuster);
            return paket;
        }

        static string Spielsprache(string haupt)
        {
            string pfad = Path.Combine(haupt, "fallout2.cfg");
            string sprache = !File.Exists(pfad) ? "" : Regex.Match(Bytes.GetString(File.ReadAllBytes(pfad)), @"^[ \t]*language[ \t]*=[ \t]*([a-z_]{2,30})[ \t]*\r?$", RegexOptions.Multiline | RegexOptions.IgnoreCase).Groups[1].Value.ToLowerInvariant();
            return sprache == "english" ? "" : sprache;
        }

        static Patchfassung Finden(Art art, Dictionary<string, object> antwort, IEnumerable dateien, string muster)
        {
            foreach (object eine in dateien)
            {
                var datei = eine as Dictionary<string, object>;
                if (datei == null || !Regex.IsMatch(Feld(datei, "name"), muster)) continue;
                Match tag = Regex.Match(Feld(datei, "updated_at"), @"^([0-9]{4}-[0-9]{2}-[0-9]{2})T([0-9]{2}):([0-9]{2})");
                var neu = new Patchfassung { Titel = art.Titel, Name = !art.NachDatum ? Feld(antwort, "tag_name") : tag.Success ? tag.Result("$1.$2$3") : "", Adresse = Feld(datei, "browser_download_url") };
                Match summe = Regex.Match(Feld(datei, "digest"), @"^sha256:([0-9a-fA-F]{64})\z");
                neu.Pruefsumme = summe.Groups[1].Value.ToLowerInvariant();
                long.TryParse(Feld(datei, "size"), out neu.Groesse);
                if (!summe.Success || neu.Groesse <= 0 || neu.Groesse > GroessteZip || !Regex.IsMatch(neu.Name, @"^[\w.\-]{1,40}\z")
                    || !neu.Adresse.StartsWith(art.Downloads, StringComparison.Ordinal)) break;
                return neu;
            }
            return null;
        }

        static string Feld(Dictionary<string, object> von, string name)
        {
            object wert;
            return von.TryGetValue(name, out wert) && wert != null ? Convert.ToString(wert, System.Globalization.CultureInfo.InvariantCulture) : "";
        }

        public static byte[] Laden(Patchfassung neu)
        {
            if (neu.Dazu != null) neu.Dazu.Inhalt = Laden(neu.Dazu);
            byte[] zip = Abruf(neu.Adresse, GroessteZip);
            if (zip.Length != neu.Groesse || Summe(zip) != neu.Pruefsumme)
                throw new InvalidDataException(Sprache.T("Der Download von " + neu.Titel + " ist unvollständig oder beschädigt. Es wurde nichts verändert.",
                    "The " + neu.Titel + " download is incomplete or damaged. Nothing was changed."));
            return zip;
        }

        public static string Genau(string titel, string fassung)
        {
            Match tag = Regex.Match(fassung, @"^([0-9]{4})-([0-9]{2})-([0-9]{2})\.[0-9]{4}\z");
            return titel + " " + (tag.Success ? Sprache.T(tag.Result("vom $3.$2.$1"), tag.Result("from $1-$2-$3")) : fassung);
        }

        static string Summe(byte[] inhalt)
        {
            using (SHA256 sha = SHA256.Create()) return BitConverter.ToString(sha.ComputeHash(inhalt)).Replace("-", "").ToLowerInvariant();
        }

        static string Summe(string pfad) { return Summe(File.ReadAllBytes(pfad)); }

        class Datei { public string Pfad, Summe, Sicherung; }

        class Stand
        {
            public string Fassung = "";
            public byte[] Ini;
            public readonly List<Datei> Dateien = new List<Datei>(), Exes = new List<Datei>();
            public readonly List<string> Ordner = new List<string>();
            public readonly Dictionary<string, Modus> Vorher = new Dictionary<string, Modus>();
            public readonly List<string> Intro = new List<string>(), Ui = new List<string>();
            public readonly List<Datei> Weg = new List<Datei>();
            public readonly Dictionary<string, byte[]> Werk = new Dictionary<string, byte[]>(StringComparer.OrdinalIgnoreCase);
            public string Daten;

            public static Stand Lesen(string haupt)
            {
                string pfad = Path.Combine(haupt, Welche(haupt).Merkdatei);
                if (!File.Exists(pfad)) return null;
                var stand = new Stand();
                foreach (string zeile in File.ReadAllLines(pfad, Utf8))
                {
                    int gleich = zeile.IndexOf('=');
                    if (gleich < 1) continue;
                    string was = zeile.Substring(0, gleich);
                    string[] teile = zeile.Substring(gleich + 1).Split('\t');
                    if (was == "fassung") stand.Fassung = teile[0];
                    else if (was == "ini") try { stand.Ini = Convert.FromBase64String(teile[0]); } catch (FormatException) { }
                    if (!Sicher(teile[0])) continue;
                    if (was == "ordner") stand.Ordner.Add(teile[0]);
                    else if (was == "intro") stand.Intro.Add(teile[0]);
                    else if (was == "ui") stand.Ui.Add(teile[0]);
                    else if (was == "daten") stand.Daten = teile[0];
                    else if (was == "weg" && teile.Length == 2 && Sicher(teile[1])) stand.Weg.Add(new Datei { Pfad = teile[0], Sicherung = teile[1] });
                    else if (was == "werk" && teile.Length == 2) try { stand.Werk[teile[0]] = Convert.FromBase64String(teile[1]); } catch (FormatException) { }
                    else if (was == "datei" && teile.Length == 3 && (teile[2] == "" || Sicher(teile[2]))) stand.Dateien.Add(new Datei { Pfad = teile[0], Summe = teile[1], Sicherung = teile[2] });
                    else if (was == "vorher" && teile.Length == 2)
                    {
                        Modus modus;
                        if (Enum.TryParse(teile[1], out modus)) stand.Vorher[teile[0]] = modus;
                    }
                    else if (was == "exe" && teile.Length == 2) stand.Exes.Add(new Datei { Pfad = teile[0], Summe = teile[1] });
                }
                return stand;
            }

            public byte[] AlsDatei()
            {
                var text = new StringBuilder("fassung=" + Fassung + "\r\n");
                foreach (Datei d in Dateien) text.Append("datei=" + d.Pfad + "\t" + d.Summe + "\t" + d.Sicherung + "\r\n");
                foreach (string o in Ordner) text.Append("ordner=" + o + "\r\n");
                foreach (Datei d in Exes) text.Append("exe=" + d.Pfad + "\t" + d.Summe + "\r\n");
                foreach (KeyValuePair<string, Modus> v in Vorher) text.Append("vorher=" + v.Key + "\t" + v.Value + "\r\n");
                foreach (string i in Intro) text.Append("intro=" + i + "\r\n");
                foreach (string i in Ui) text.Append("ui=" + i + "\r\n");
                if (Daten != null) text.Append("daten=" + Daten + "\r\n");
                foreach (Datei d in Weg) text.Append("weg=" + d.Pfad + "\t" + d.Sicherung + "\r\n");
                foreach (KeyValuePair<string, byte[]> w in Werk) text.Append("werk=" + w.Key + "\t" + Convert.ToBase64String(w.Value) + "\r\n");
                if (Ini != null) text.Append("ini=" + Convert.ToBase64String(Ini) + "\r\n");
                return Utf8.GetBytes(text.ToString());
            }
        }

        static bool Sicher(string pfad)
        {
            if (pfad == "" || pfad.Length > 200 || pfad.IndexOfAny(Path.GetInvalidPathChars()) >= 0) return false;
            return Array.TrueForAll(pfad.Split('\\'), t => t != "" && t.TrimEnd(' ', '.') == t && t.IndexOfAny(Path.GetInvalidFileNameChars()) < 0);
        }

        public static string Eingebaut(string ordner)
        {
            string haupt = Haupt(ordner);
            Stand stand = haupt == null ? null : Stand.Lesen(haupt);
            return stand == null || !File.Exists(Path.Combine(haupt, Welche(haupt).Hauptdatei)) ? null : stand.Fassung;
        }

        public static bool Neben(string ordner)
        {
            Art art = Welche(ordner);
            return art != null && art.MitUns && Eingebaut(ordner) != null;
        }

        public static Modus Vorher(string exe)
        {
            string haupt = Haupt(Path.GetDirectoryName(exe));
            Stand stand = haupt == null ? null : Stand.Lesen(haupt);
            Teil teil = Zu(exe);
            Modus modus;
            return stand != null && teil != null && stand.Vorher.TryGetValue(teil.Exe, out modus) ? modus : Modus.Keiner;
        }

        public static bool IntroVorher(string exe) { return War(exe, stand => stand.Intro); }

        public static bool UiVorher(string exe) { return War(exe, stand => stand.Ui); }

        static bool War(string exe, Func<Stand, List<string>> was)
        {
            string haupt = Haupt(Path.GetDirectoryName(exe));
            Stand stand = haupt == null ? null : Stand.Lesen(haupt);
            Teil teil = Zu(exe);
            return stand != null && teil != null && was(stand).Contains(teil.Exe);
        }

        public static string[] Ordner(string haupt)
        {
            return Array.ConvertAll(Array.FindAll(Welche(haupt).Teile, t => File.Exists(Path.Combine(haupt, t.Ordner, t.Exe))), t => Path.GetDirectoryName(Path.Combine(haupt, t.Ordner, t.Exe)));
        }

        static bool Laeuft(string haupt)
        {
            foreach (Teil teil in Welche(haupt).Teile)
            {
                string exe = Path.Combine(haupt, teil.Ordner, teil.Exe);
                if (!File.Exists(exe) || (File.GetAttributes(exe) & FileAttributes.ReadOnly) != 0) continue;
                try { using (new FileStream(exe, FileMode.Open, FileAccess.ReadWrite, FileShare.None)) { } }
                catch (IOException) { return true; }
            }
            return false;
        }

        public static Ergebnis Einbauen(string ordner, byte[] zip, string fassung) { return Einbauen(ordner, zip, fassung, null); }

        public static Ergebnis Einbauen(string ordner, byte[] zip, string fassung, byte[] sprachen)
        {
            Art art;
            string haupt = Haupt(ordner, out art);
            Dictionary<string, byte[]> inhalt = Auspacken(zip, art);
            if (art.Daten != null) Zurechtlegen(inhalt, art, haupt, sprachen);
            if (Laeuft(haupt)) return new Ergebnis(Ausgang.Abgelehnt, Kern.LaeuftNoch);

            Stand alt = Stand.Lesen(haupt);
            var neu = new Stand { Fassung = fassung };
            if (art.Einstellungen != null) neu.Ini = inhalt[art.Einstellungen] = Umgehen(fassung, inhalt[art.Einstellungen]);
            foreach (Teil teil in Welche(haupt).Teile)
            {
                Modus modus;
                string exe = Path.Combine(haupt, teil.Ordner, teil.Exe);
                if (alt != null && alt.Vorher.TryGetValue(teil.Exe, out modus))
                {
                    neu.Vorher[teil.Exe] = modus;
                    if (alt.Intro.Contains(teil.Exe)) neu.Intro.Add(teil.Exe);
                    if (alt.Ui.Contains(teil.Exe)) neu.Ui.Add(teil.Exe);
                }
                else if (File.Exists(exe) && (modus = Kern.ModusVon(Path.GetDirectoryName(exe))) != Modus.Keiner && modus != Modus.Ohne)
                {
                    neu.Vorher[teil.Exe] = modus;
                    if (Kern.An(Path.GetDirectoryName(exe), Vorspann.Schalter)) neu.Intro.Add(teil.Exe);
                    if (Kern.An(Path.GetDirectoryName(exe), art.Schalter)) neu.Ui.Add(teil.Exe);
                }
            }
            string ini = art.Einstellungen == null ? "" : Path.Combine(haupt, art.Einstellungen);
            if (File.Exists(ini) && alt != null && alt.Ini != null) inhalt[art.Einstellungen] = Uebernehmen(neu.Ini, File.ReadAllBytes(ini), Umgehen(alt.Fassung, alt.Ini));
            else if (File.Exists(ini)) inhalt[art.Einstellungen] = Umgehen(fassung, Uebernehmen(neu.Ini, File.ReadAllBytes(ini), null));
            else if (art.Einstellungen == null)
                foreach (string name in new List<string>(inhalt.Keys))
                    if (name != art.Hauptdatei && (alt == null || !alt.Dateien.Exists(d => d.Pfad.Equals(name, StringComparison.OrdinalIgnoreCase)))
                        && File.Exists(Path.Combine(haupt, name)) && Summe(Path.Combine(haupt, name)) == Summe(inhalt[name])) inhalt.Remove(name);

            foreach (string name in art.Inis)
            {
                byte[] werk;
                if (!inhalt.TryGetValue(name, out werk)) continue;
                neu.Werk[name] = werk;
                string hier = Path.Combine(haupt, name);
                if (!File.Exists(hier)) continue;
                if (alt != null && alt.Werk.ContainsKey(name)) inhalt[name] = Uebernehmen(werk, File.ReadAllBytes(hier), alt.Werk[name]);
                else if (alt == null && name == "f2_res.ini") inhalt[name] = Uebernehmen(werk, File.ReadAllBytes(hier), null, "main|scr_width", "main|scr_height", "main|scale_2x");
            }

            foreach (Teil teil in Welche(haupt).Teile)
            {
                string pfad = Path.Combine(teil.Ordner, teil.Exe), exe = Path.Combine(haupt, pfad);
                if (!File.Exists(exe)) continue;
                Datei vorher = alt == null ? null : alt.Exes.Find(d => d.Pfad == pfad);
                neu.Exes.Add(vorher != null && Original(exe, vorher.Summe) != null ? vorher : new Datei { Pfad = pfad, Summe = Summe(exe) });
            }

            using (var schritte = new Schritte())
            {
                var fertige = new Dictionary<string, string>();
                var neueOrdner = new List<string>();
                if (art.Daten != null)
                {
                    schritte.Schreiben(Path.Combine(haupt, art.Merkdatei), new byte[0]);
                    neu.Daten = alt != null && alt.Daten != null ? alt.Daten : DatenTauschen(schritte, haupt, art);
                    if (alt == null && Kern.IntroVonUns(haupt)) Vorspann.Stellen(schritte, haupt, false);
                }
                foreach (KeyValuePair<string, byte[]> d in inhalt)
                {
                    string unter = Path.GetDirectoryName(d.Key);
                    for (string o = Temporaer(haupt, art, d.Key) == Path.Combine(haupt, d.Key) ? unter : ""; o != ""; o = Path.GetDirectoryName(o))
                        if (!Directory.Exists(Path.Combine(haupt, o)) || (alt != null && alt.Ordner.Contains(o))) { if (!neu.Ordner.Contains(o)) neu.Ordner.Add(o); }
                    for (string o = unter; o != "" && !Directory.Exists(Path.Combine(haupt, o)); o = Path.GetDirectoryName(o)) neueOrdner.Add(o);
                    neueOrdner.Reverse();
                    foreach (string o in neueOrdner) schritte.OrdnerAnlegen(Path.Combine(haupt, o));
                    neueOrdner.Clear();
                    fertige[d.Key] = schritte.Schreiben(Temporaer(haupt, art, d.Key), d.Value);
                }

                if (alt != null) Raus(schritte, haupt, art, alt, new List<string>());
                foreach (string name in art.Weg)
                {
                    string[] da = Directory.GetFiles(haupt, name);
                    if (da.Length == 0) continue;
                    string pfad = da[0], sicherung = Kern.FreierName(pfad);
                    schritte.Umbenennen(pfad, Path.Combine(haupt, sicherung));
                    neu.Weg.Add(new Datei { Pfad = Path.GetFileName(pfad), Sicherung = sicherung });
                }
                foreach (KeyValuePair<string, byte[]> d in inhalt)
                {
                    string ziel = Path.Combine(haupt, d.Key), sicherung = "";
                    Vermerk unsere = File.Exists(ziel) ? Vermerk.AusDll(ziel) : null;
                    if (unsere != null)
                    {
                        schritte.Weglegen(ziel);
                        string davor = unsere.DllSicherung;
                        if (!string.IsNullOrEmpty(davor) && File.Exists(Path.Combine(Path.GetDirectoryName(ziel), davor))) sicherung = Path.Combine(Path.GetDirectoryName(d.Key), davor);
                    }
                    else if (File.Exists(ziel))
                    {
                        sicherung = Path.Combine(Path.GetDirectoryName(d.Key), Kern.FreierName(ziel));
                        schritte.Umbenennen(ziel, Path.Combine(haupt, sicherung));
                    }
                    schritte.Umbenennen(fertige[d.Key], ziel);
                    neu.Dateien.Add(new Datei { Pfad = d.Key, Summe = Summe(d.Value), Sicherung = sicherung });
                }
                string merk = Path.Combine(haupt, art.Merkdatei);
                schritte.Umbenennen(schritte.Schreiben(merk, neu.AlsDatei()), merk);
                schritte.Fertig();
            }
            if (alt != null) LeereWeg(haupt, alt);
            return new Ergebnis(Ausgang.Eingerichtet, alt == null ? Installiert(ordner, fassung)
                : art.NachDatum ? Aktualisiert(ordner, alt.Fassung, fassung) : Sprache.T(art.Titel + " ist jetzt auf " + fassung + ".", art.Titel + " is now at " + fassung + "."));
        }

        internal static string Aktualisiert(string ordner, string von, string auf)
        {
            Art art = Welche(ordner);
            if (art.NachDatum) return Sprache.T(art.Titel + " wurde aktualisiert. Jetzt da: " + Genau(art.Titel, auf) + ".", art.Titel + " was updated. Now installed: " + Genau(art.Titel, auf) + ".");
            return Sprache.T(art.Titel + " wurde von " + von + " auf " + auf + " aktualisiert.", art.Titel + " was updated from " + von + " to " + auf + ".");
        }

        internal static string Installiert(string ordner, string fassung)
        {
            Art art = Welche(ordner);
            if (art != Arten[0]) return Sprache.T(Genau(art.Titel, fassung) + " ist installiert.",
                Genau(art.Titel, fassung) + " is installed.");
            return Sprache.T("EchoPatch " + fassung + " ist installiert. Beim ersten Start fragt er, ob er FEAR.exe ändern darf.",
                "EchoPatch " + fassung + " is installed. On first launch it asks whether it may change FEAR.exe.");
        }

        public static Ergebnis Entfernen(string ordner)
        {
            Art art;
            string haupt = Haupt(ordner, out art);
            Stand alt = haupt == null ? null : Stand.Lesen(haupt);
            if (alt == null) return new Ergebnis(Ausgang.Entfernt, Kern.Entfernt);
            if (Laeuft(haupt)) return new Ergebnis(Ausgang.Abgelehnt, Kern.LaeuftNoch);

            var geblieben = new List<string>();
            using (var schritte = new Schritte())
            {
                Raus(schritte, haupt, art, alt, geblieben);
                if (art.Selbst != null && alt.Ordner.Contains(Path.GetDirectoryName(art.Selbst)) && File.Exists(Path.Combine(haupt, art.Selbst))) schritte.Weglegen(Path.Combine(haupt, art.Selbst));
                foreach (Datei d in alt.Exes)
                {
                    string exe = Path.Combine(haupt, d.Pfad), original = Original(exe, d.Summe);
                    if (original == null) { if (File.Exists(exe)) geblieben.Add(d.Pfad); continue; }
                    if (original == exe) continue;
                    if (File.Exists(exe)) schritte.Weglegen(exe);
                    schritte.Umbenennen(original, exe);
                }
                if (alt.Daten != null) DatenZurueck(schritte, haupt, art, alt.Daten);
                schritte.Fertig();
            }
            LeereWeg(haupt, alt);
            string daten = alt.Daten == null ? "" : DatenAufraeumen(haupt, art);
            return new Ergebnis(Ausgang.Entfernt, Sprache.T(art.Titel + " ist entfernt.", art.Titel + " has been removed.") + daten + (geblieben.Count == 0 ? ""
                : Sprache.T(" Inzwischen geändert und deshalb noch da: ", " Changed in the meantime and therefore still there: ") + string.Join(", ", geblieben.ToArray())));
        }

        static void LeereWeg(string haupt, Stand alt)
        {
            alt.Ordner.Sort((a, b) => b.Length - a.Length);
            foreach (string o in alt.Ordner)
            {
                string pfad = Path.Combine(haupt, o);
                try { if (Directory.Exists(pfad) && Directory.GetFileSystemEntries(pfad).Length == 0) Directory.Delete(pfad); }
                catch (IOException) { }
                catch (UnauthorizedAccessException) { }
            }
        }

        static void Raus(Schritte schritte, string haupt, Art art, Stand alt, List<string> geblieben)
        {
            foreach (Datei d in alt.Dateien)
            {
                string pfad = Path.Combine(haupt, d.Pfad);
                if (File.Exists(pfad))
                {
                    if (d.Pfad != art.Einstellungen && Array.IndexOf(art.Inis, d.Pfad) < 0 && Summe(pfad) != d.Summe) { geblieben.Add(d.Pfad); continue; }
                    schritte.Weglegen(pfad, Temporaer(haupt, art, d.Pfad));
                }
                if (d.Sicherung != "" && File.Exists(Path.Combine(haupt, d.Sicherung))) schritte.Umbenennen(Path.Combine(haupt, d.Sicherung), pfad);
            }
            foreach (Datei d in alt.Weg)
                if (!File.Exists(Path.Combine(haupt, d.Pfad)) && File.Exists(Path.Combine(haupt, d.Sicherung))) schritte.Umbenennen(Path.Combine(haupt, d.Sicherung), Path.Combine(haupt, d.Pfad));
            schritte.Weglegen(Path.Combine(haupt, art.Merkdatei));
        }

        static string Temporaer(string haupt, Art art, string pfad)
        {
            return Path.Combine(haupt, art.Daten != null && pfad.StartsWith(art.Daten + "\\", StringComparison.OrdinalIgnoreCase) ? Path.GetFileName(pfad) : pfad);
        }

        const string Musik = @"sound\music";

        static void MusikMitnehmen(Schritte schritte, string von, string nach)
        {
            if (!Directory.Exists(Path.Combine(von, Musik)) || Directory.Exists(Path.Combine(nach, Musik))) return;
            Directory.CreateDirectory(Path.GetDirectoryName(Path.Combine(nach, Musik)));
            schritte.Umbenennen(Path.Combine(von, Musik), Path.Combine(nach, Musik));
        }

        static string DatenTauschen(Schritte schritte, string haupt, Art art)
        {
            string daten = Path.Combine(haupt, art.Daten), eigene = daten + MitPatch, name = Keiner;
            bool da = Directory.Exists(daten);
            if (!Directory.Exists(eigene))
            {
                schritte.OrdnerAnlegen(eigene);
                if (da) foreach (string muster in new[] { "*.txt", "*.gcd" }) foreach (string datei in Directory.GetFiles(daten, muster)) File.Copy(datei, Path.Combine(eigene, Path.GetFileName(datei)));
            }
            if (da)
            {
                MusikMitnehmen(schritte, daten, eigene);
                string weg = daten + OhnePatch;
                name = Directory.Exists(weg) ? Kern.FreierName(weg) : Path.GetFileName(weg);
                schritte.Umbenennen(daten, Path.Combine(haupt, name));
            }
            schritte.Umbenennen(eigene, daten);
            return name;
        }

        static void DatenZurueck(Schritte schritte, string haupt, Art art, string name)
        {
            string daten = Path.Combine(haupt, art.Daten), eigene = daten + MitPatch, original = name == Keiner ? null : Path.Combine(haupt, name);
            if (original != null && !Directory.Exists(original)) return;
            if (Directory.Exists(daten))
            {
                if (original != null) MusikMitnehmen(schritte, daten, original);
                schritte.Umbenennen(daten, Directory.Exists(eigene) ? Path.Combine(haupt, Kern.FreierName(eigene)) : eigene);
            }
            if (original != null) schritte.Umbenennen(original, daten);
        }

        static string DatenAufraeumen(string haupt, Art art)
        {
            string daten = Path.Combine(haupt, art.Daten), eigene = daten + MitPatch;
            if (!Directory.Exists(eigene)) return "";
            try
            {
                string[] dateien = Directory.GetFiles(eigene, "*", SearchOption.AllDirectories);
                if (Array.TrueForAll(dateien, d => { string dort = daten + d.Substring(eigene.Length); return File.Exists(dort) && Summe(dort) == Summe(d); }))
                {
                    Directory.Delete(eigene, true);
                    return "";
                }
                if (!Array.Exists(dateien, d => Path.GetFileName(d).Equals("SAVE.DAT", StringComparison.OrdinalIgnoreCase))) return "";
            }
            catch (IOException) { return ""; }
            catch (UnauthorizedAccessException) { return ""; }
            return Sprache.T(" Die Spielstände damit bleiben für das nächste Installieren da.", " Its saves are kept for the next time you install it.");
        }

        static void Zurechtlegen(Dictionary<string, byte[]> inhalt, Art art, string haupt, byte[] sprachen)
        {
            byte[] exe, reihenfolge;
            if (inhalt.TryGetValue(art.GleicheExe, out exe) && Summe(exe) != Summe(Path.Combine(haupt, art.Teile[0].Exe)))
                throw new InvalidDataException(Sprache.T("Dein Fallout 2 ist eine andere Fassung als die, zu der " + art.Titel + " passt. Es wurde nichts verändert.",
                    "Your Fallout 2 isn't the version " + art.Titel + " is made for. Nothing was changed."));
            inhalt.Remove(art.GleicheExe);
            foreach (string name in art.Auslassen) inhalt.Remove(name);
            foreach (string[] platz in art.Woanders)
            {
                byte[] datei;
                if (!inhalt.TryGetValue(platz[0], out datei)) throw Unbekannt(art);
                inhalt.Remove(platz[0]);
                inhalt[platz[1]] = datei;
            }
            foreach (string pfad in inhalt.Keys)
                if (pfad.StartsWith(art.Daten + @"\savegame\", StringComparison.OrdinalIgnoreCase)) throw Unbekannt(art);

            string sprache = Spielsprache(haupt), texte = "upu_" + sprache + ".dat";
            if (sprache == "" || !inhalt.TryGetValue(Reihenfolge, out reihenfolge) || !Regex.IsMatch(Bytes.GetString(reihenfolge), "^" + Regex.Escape(texte) + @"[ \t]*\r?$", RegexOptions.Multiline | RegexOptions.IgnoreCase)) return;
            if (sprachen == null) throw Unbekannt(art);
            using (var archiv = new ZipArchive(new MemoryStream(sprachen)))
                foreach (ZipArchiveEntry eintrag in archiv.Entries)
                {
                    if (!eintrag.Name.Equals(texte, StringComparison.OrdinalIgnoreCase)) continue;
                    using (Stream quelle = eintrag.Open())
                    using (var ziel = new MemoryStream())
                    {
                        var puffer = new byte[65536];
                        for (int n; (n = quelle.Read(puffer, 0, puffer.Length)) > 0; ziel.Write(puffer, 0, n))
                            if (ziel.Length + n > GroessterInhalt) throw Unbekannt(art);
                        inhalt[@"mods\" + texte] = ziel.ToArray();
                    }
                    return;
                }
            throw Unbekannt(art);
        }

        static string Original(string exe, string summe)
        {
            if (File.Exists(exe) && Summe(exe) == summe) return exe;
            for (int i = 0; i < 20; i++)
            {
                string sicherung = exe + ".bak" + (i == 0 ? "" : i.ToString());
                if (File.Exists(sicherung) && Summe(sicherung) == summe) return sicherung;
            }
            return null;
        }

        static Dictionary<string, byte[]> Auspacken(byte[] zip, Art art)
        {
            var inhalt = new Dictionary<string, byte[]>(StringComparer.OrdinalIgnoreCase);
            long zusammen = 0;
            using (var archiv = new ZipArchive(new MemoryStream(zip)))
                foreach (ZipArchiveEntry eintrag in archiv.Entries)
                {
                    string pfad = eintrag.FullName.Replace('/', '\\');
                    if (pfad.EndsWith("\\", StringComparison.Ordinal)) continue;
                    if (!Sicher(pfad) || inhalt.ContainsKey(pfad) || pfad.StartsWith("savegame\\", StringComparison.OrdinalIgnoreCase) || Array.Exists(art.Teile, t => t.Exe.Equals(Path.GetFileName(pfad), StringComparison.OrdinalIgnoreCase))) throw Unbekannt(art);
                    using (Stream quelle = eintrag.Open())
                    using (var ziel = new MemoryStream())
                    {
                        var puffer = new byte[65536];
                        for (int n; (n = quelle.Read(puffer, 0, puffer.Length)) > 0; ziel.Write(puffer, 0, n))
                            if ((zusammen += n) > GroessterInhalt) throw Unbekannt(art);
                        inhalt[pfad] = ziel.ToArray();
                    }
                }
            if (!inhalt.ContainsKey(art.Hauptdatei) || (art.Einstellungen != null && !inhalt.ContainsKey(art.Einstellungen))) throw Unbekannt(art);
            return inhalt;
        }

        static readonly Regex Zeile = new Regex(@"^[ \t]*(?:\[(?<abschnitt>[^\]\r\n]+)\]|(?<name>[^;#=\[\r\n][^=\r\n]*?)[ \t]*=[ \t]*(?<wert>[^\r\n]*?))[ \t]*(?=\r?$)", RegexOptions.Multiline);

        static byte[] Uebernehmen(byte[] neu, byte[] hier, byte[] ab, params string[] nur)
        {
            Dictionary<string, string> eigene = Werte(hier), werk = ab == null ? new Dictionary<string, string>() : Werte(ab);
            string abschnitt = "";
            return Bytes.GetBytes(Zeile.Replace(Bytes.GetString(neu), delegate(Match m)
            {
                if (m.Groups["abschnitt"].Success) { abschnitt = m.Groups["abschnitt"].Value; return m.Value; }
                string name = (abschnitt + "|" + m.Groups["name"].Value).ToLowerInvariant(), wert, vorher;
                if (nur.Length > 0 && Array.IndexOf(nur, name) < 0) return m.Value;
                if (!eigene.TryGetValue(name, out wert) || (werk.TryGetValue(name, out vorher) && vorher == wert)) return m.Value;
                Group alt = m.Groups["wert"];
                return m.Value.Remove(alt.Index - m.Index, alt.Length).Insert(alt.Index - m.Index, wert);
            }));
        }

        const string Kaputt = "6.0.0", Ursache = "fixes|aifixes";

        static byte[] Umgehen(string fassung, byte[] ini)
        {
            if (fassung != Kaputt) return ini;
            string wert, abschnitt = "";
            if (!Werte(ini).TryGetValue(Ursache, out wert) || wert == "0") return ini;
            return Bytes.GetBytes(Zeile.Replace(Bytes.GetString(ini), delegate(Match m)
            {
                if (m.Groups["abschnitt"].Success) { abschnitt = m.Groups["abschnitt"].Value; return m.Value; }
                if ((abschnitt + "|" + m.Groups["name"].Value).ToLowerInvariant() != Ursache) return m.Value;
                Group alt = m.Groups["wert"];
                return m.Value.Remove(alt.Index - m.Index, alt.Length).Insert(alt.Index - m.Index, "0");
            }));
        }

        public static bool Nachzustellen(string ordner)
        {
            string haupt = Haupt(ordner);
            Stand stand = haupt == null ? null : Stand.Lesen(haupt);
            return stand != null && stand.Ini != null && Umgehen(stand.Fassung, stand.Ini) != stand.Ini;
        }

        public static Ergebnis Nachstellen(string ordner)
        {
            if (!Nachzustellen(ordner)) return new Ergebnis(Ausgang.Eingerichtet, "");
            string haupt = Haupt(ordner), ini = Path.Combine(haupt, Welche(haupt).Einstellungen);
            if (Laeuft(haupt)) return new Ergebnis(Ausgang.Abgelehnt, Kern.LaeuftNoch);
            Stand stand = Stand.Lesen(haupt);
            stand.Ini = Umgehen(stand.Fassung, stand.Ini);
            using (var schritte = new Schritte())
            {
                if (File.Exists(ini)) schritte.Ersetzen(ini, Umgehen(stand.Fassung, File.ReadAllBytes(ini)));
                schritte.Ersetzen(Path.Combine(haupt, Welche(haupt).Merkdatei), stand.AlsDatei());
                schritte.Fertig();
            }
            return new Ergebnis(Ausgang.Eingerichtet, "");
        }

        public static bool Umgangen(string ordner)
        {
            if (Eingebaut(ordner) != Kaputt) return false;
            string ini = Path.Combine(Haupt(ordner), Welche(ordner).Einstellungen), wert;
            return File.Exists(ini) && Werte(File.ReadAllBytes(ini)).TryGetValue(Ursache, out wert) && wert == "0";
        }

        static Dictionary<string, string> Werte(byte[] ini)
        {
            var werte = new Dictionary<string, string>();
            string abschnitt = "";
            foreach (Match m in Zeile.Matches(Bytes.GetString(ini)))
                if (m.Groups["abschnitt"].Success) abschnitt = m.Groups["abschnitt"].Value;
                else werte[(abschnitt + "|" + m.Groups["name"].Value).ToLowerInvariant()] = m.Groups["wert"].Value;
            return werte;
        }
    }
}
