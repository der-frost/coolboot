using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Runtime.InteropServices;
using System.Text;
using System.Text.RegularExpressions;

namespace DxwndAlternative
{
    public class Eintrag
    {
        public string Exe = "";
        public string Angaben = "";
        public string Startordner = "";

        public static Eintrag AusZeile(string zeile)
        {
            string[] teile = zeile.Split('\t');
            return new Eintrag { Exe = teile[0].Trim(), Angaben = teile.Length > 1 ? teile[1] : "", Startordner = teile.Length > 2 ? teile[2] : "" };
        }

        public string AlsZeile()
        {
            return (Exe + "\t" + Angaben.Replace('\t', ' ') + "\t" + Startordner).TrimEnd('\t');
        }
    }

    public class Spieleliste
    {
        readonly string datei;

        public Spieleliste(string datei)
        {
            this.datei = datei;
        }

        public static string Standard
        {
            get { return Ort(Environment.GetFolderPath(Environment.SpecialFolder.ApplicationData)); }
        }

        public static string Ort(string daten)
        {
            string neu = Path.Combine(daten, "coolboot", "spiele.txt");
            string alt = Array.Find(new[] { "coldboot", "dxwnd_alternative" }, name => File.Exists(Path.Combine(daten, name, "spiele.txt")));
            if (File.Exists(neu) || alt == null) return neu;
            alt = Path.Combine(daten, alt, "spiele.txt");
            try
            {
                Directory.CreateDirectory(Path.GetDirectoryName(neu));
                File.Copy(alt, neu);
                return neu;
            }
            catch (IOException) { return alt; }
            catch (UnauthorizedAccessException) { return alt; }
        }

        const string GesehenZeile = "; Hinweis gesehen", AusgeblendetZeile = "; Ausgeblendet ";

        public bool HinweisGesehen
        {
            get { return File.Exists(datei) && Array.IndexOf(File.ReadAllLines(datei, Encoding.UTF8), GesehenZeile) >= 0; }
        }

        public void HinweisMerken()
        {
            Schreiben(Lesen(), true, Ausgeblendet);
        }

        public List<string> Ausgeblendet
        {
            get
            {
                var nummern = new List<string>();
                if (!File.Exists(datei)) return nummern;
                foreach (string zeile in File.ReadAllLines(datei, Encoding.UTF8))
                    if (zeile.StartsWith(AusgeblendetZeile, StringComparison.Ordinal)) nummern.Add(zeile.Substring(AusgeblendetZeile.Length));
                return nummern;
            }
        }

        public void Ausblenden(string nummer)
        {
            List<string> nummern = Ausgeblendet;
            if (nummern.Contains(nummer)) return;
            nummern.Add(nummer);
            Schreiben(Lesen(), HinweisGesehen, nummern);
        }

        public void Einblenden(string nummer)
        {
            List<string> nummern = Ausgeblendet;
            if (nummern.RemoveAll(n => nummer == null ? !n.StartsWith(RechteAnfang, StringComparison.Ordinal) : n == nummer) > 0) Schreiben(Lesen(), HinweisGesehen, nummern);
        }

        const string RechteAnfang = "Administrator ", RechteWeg = RechteAnfang + "weg ", RechteBleibt = RechteAnfang + "nein ", RechteAlt = RechteAnfang + "bleibt ";

        public bool? OhneAdministrator(string exe)
        {
            List<string> zeilen = Ausgeblendet;
            if (AdministratorWoerter(exe) != null) return true;
            return zeilen.Exists(z => z.Equals(RechteBleibt + exe, StringComparison.OrdinalIgnoreCase)) ? (bool?)false : null;
        }

        public string AdministratorWoerter(string exe, bool nutzer = false)
        {
            string zeile = Ausgeblendet.Find(z => IstWeg(z, exe));
            if (zeile == null) return null;
            string[] stuecke = zeile.Split('|');
            return nutzer ? (stuecke.Length > 2 ? stuecke[2] : "") : stuecke.Length > 1 ? stuecke[1] : "RUNASADMIN";
        }

        static bool IstWeg(string zeile, string exe) { return (zeile + "|").StartsWith(RechteWeg + exe + "|", StringComparison.OrdinalIgnoreCase); }

        public void AdministratorMerken(string exe, bool? weg, string woerter = null)
        {
            List<string> zeilen = Ausgeblendet;
            zeilen.RemoveAll(z => IstWeg(z, exe) || z.Equals(RechteAlt + exe, StringComparison.OrdinalIgnoreCase) || z.Equals(RechteBleibt + exe, StringComparison.OrdinalIgnoreCase));
            if (weg != null) zeilen.Add((weg.Value ? RechteWeg : RechteBleibt) + exe + (weg.Value && woerter != null ? "|" + woerter : ""));
            Schreiben(Lesen(), HinweisGesehen, zeilen);
        }

        public List<Eintrag> Lesen()
        {
            var liste = new List<Eintrag>();
            if (!File.Exists(datei)) return liste;
            foreach (string zeile in File.ReadAllLines(datei, Encoding.UTF8))
                if (zeile.Trim() != "" && zeile != GesehenZeile && !zeile.StartsWith(AusgeblendetZeile, StringComparison.Ordinal)) liste.Add(Eintrag.AusZeile(zeile));
            return liste;
        }

        public void Dazu(Eintrag spiel)
        {
            List<Eintrag> liste = Lesen();
            int stelle = liste.FindIndex(e => ImSelbenOrdner(e.Exe, spiel.Exe));
            if (stelle < 0) liste.Add(spiel);
            else liste[stelle] = spiel;
            Schreiben(liste, HinweisGesehen, Ausgeblendet);
        }

        public void Weg(string exe)
        {
            List<Eintrag> liste = Lesen();
            liste.RemoveAll(e => ImSelbenOrdner(e.Exe, exe));
            Schreiben(liste, HinweisGesehen, Ausgeblendet);
        }

        static bool ImSelbenOrdner(string a, string b)
        {
            return Path.GetDirectoryName(a).Equals(Path.GetDirectoryName(b), StringComparison.OrdinalIgnoreCase);
        }

        void Schreiben(List<Eintrag> liste, bool hinweisGesehen, List<string> ausgeblendet)
        {
            Directory.CreateDirectory(Path.GetDirectoryName(datei));
            List<string> zeilen = liste.ConvertAll(e => e.AlsZeile());
            zeilen.InsertRange(0, ausgeblendet.ConvertAll(n => AusgeblendetZeile + n));
            if (hinweisGesehen) zeilen.Insert(0, GesehenZeile);
            string neu = datei + ".neu";
            File.WriteAllLines(neu, zeilen.ToArray(), new UTF8Encoding(false));
            if (File.Exists(datei)) File.Replace(neu, datei, null);
            else File.Move(neu, datei);
        }

        [DllImport("shlwapi", CharSet = CharSet.Unicode)] static extern int StrCmpLogicalW(string a, string b);

        public static int Vergleichen(string nameA, string exeA, string nameB, string exeB)
        {
            int ergebnis = StrCmpLogicalW(nameA, nameB);
            return ergebnis != 0 ? ergebnis : string.Compare(exeA, exeB, StringComparison.OrdinalIgnoreCase);
        }

        public static string Anzeigename(string exe)
        {
            string teil = EchoPatch.Name(exe);
            if (teil != null) return teil;
            Modul modul = Module.Zu(Path.GetDirectoryName(exe));
            if (modul != null && modul.Name != "") return modul.Name;
            Match steam = Regex.Match(exe, @"\\steamapps\\common\\([^\\]+)\\", RegexOptions.IgnoreCase);
            if (steam.Success) return steam.Groups[1].Value;
            string heroic = Heroic.NameZu(exe);
            if (heroic != null) return heroic;
            try
            {
                string produkt = FileVersionInfo.GetVersionInfo(exe).ProductName;
                if (!string.IsNullOrWhiteSpace(produkt)) return produkt.Trim();
            }
            catch (IOException) { }
            return Path.GetFileNameWithoutExtension(exe);
        }
    }
}
