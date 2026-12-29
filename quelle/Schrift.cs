using System;
using System.Collections.Generic;
using System.IO;
using System.IO.Compression;
using System.Text;
using System.Threading.Tasks;

namespace DxwndAlternative
{
    static class Schrift
    {
        const string Schalter = "ANZEIGEN";
        const string Kennung = "COLDBOOT_SCHRIFT_1";
        const int Seite = 128, Mal = 4;

        class Bild { public byte[] Alpha; public uint Farbe; public int Deckt = 1; }
        class Buchstabe { public int Code, Bild, X, Y, B, H; }
        class Tabelle { public int Groesse; public List<Buchstabe> Alle = new List<Buchstabe>(); }
        class Archiv { public List<Tabelle> Tabellen = new List<Tabelle>(); public Dictionary<int, Bild> Bilder = new Dictionary<int, Bild>(); public List<TrueType> Arten = new List<TrueType>(); }
        struct Punkt { public double X, Y; public bool Auf; }
        struct Kante { public double Y0, Y1, X, Schritt; public int Richtung; }

        static readonly byte[] Keine = new byte[4];

        public static byte[] Holen(string ordner, string dll, List<string> angeschaltet)
        {
            if (!Noetig(ordner, angeschaltet)) return null;
            byte[] alt = AusDll(dll);
            if (alt != null && alt.Length > Keine.Length || Kern.Laeuft(ordner)) return alt;
            return Bauen(ordner) ?? Keine;
        }

        public static byte[] AusDll(string pfad)
        {
            if (Vermerk.AusDll(pfad) == null) return null;
            byte[] da = File.ReadAllBytes(pfad), kennung = Encoding.ASCII.GetBytes(Kennung);
            int ende = da.Length - 19;
            ende -= 4 + BitConverter.ToInt32(da, ende - 4) + kennung.Length;
            if (ende < 4) return null;
            for (int i = 0; i < kennung.Length; i++) if (da[ende + i] != kennung[i]) return null;
            int laenge = BitConverter.ToInt32(da, ende - 4);
            if (laenge <= 0 || laenge > ende - 4) return null;
            var schrift = new byte[laenge];
            Array.Copy(da, ende - 4 - laenge, schrift, 0, laenge);
            return schrift;
        }

        public static byte[] Anhaengen(byte[] dll, byte[] schrift)
        {
            using (var ziel = new MemoryStream())
            {
                ziel.Write(dll, 0, dll.Length);
                ziel.Write(schrift, 0, schrift.Length);
                ziel.Write(BitConverter.GetBytes(schrift.Length), 0, 4);
                ziel.Write(Encoding.ASCII.GetBytes(Kennung), 0, Kennung.Length);
                return ziel.ToArray();
            }
        }

        public static bool Noetig(string ordner, List<string> angeschaltet)
        {
            return angeschaltet.Contains(Schalter) && File.Exists(Path.Combine(ordner, "hitman2.exe")) && Directory.Exists(Path.Combine(ordner, "Scenes"));
        }

        public static byte[] Bauen(string ordner)
        {
            try
            {
                var seiten = new Dictionary<uint, byte[]>();
                var farben = new Dictionary<uint, uint>();
                var schriftarten = new List<TrueType>();
                string[] archive = Directory.GetFiles(Path.Combine(ordner, "Scenes"), "*.zip", SearchOption.AllDirectories);
                Array.Sort(archive, StringComparer.OrdinalIgnoreCase);
                var gelesen = new Archiv[archive.Length];
                Parallel.For(0, archive.Length, i => gelesen[i] = Versuchen(() => Lesen(archive[i])));
                foreach (Archiv archiv in gelesen)
                    if (archiv != null) foreach (TrueType t in archiv.Arten) if (!schriftarten.Exists(t.Gleich)) schriftarten.Add(t);
                foreach (Archiv archiv in gelesen)
                    if (archiv != null) Versuchen(() => { Auswerten(archiv, seiten, farben, schriftarten); return archiv; });
                return seiten.Count == 0 ? null : Packen(seiten, farben);
            }
            catch (IOException) { return null; }
            catch (UnauthorizedAccessException) { return null; }
        }

        static Archiv Versuchen(Func<Archiv> was)
        {
            try { return was(); }
            catch (IOException) { }
            catch (UnauthorizedAccessException) { }
            catch (InvalidDataException) { }
            catch (IndexOutOfRangeException) { }
            catch (ArgumentException) { }
            return null;
        }

        static byte[] Packen(Dictionary<uint, byte[]> seiten, Dictionary<uint, uint> farben)
        {
            using (var ziel = new MemoryStream())
            {
                ziel.Write(BitConverter.GetBytes(seiten.Count), 0, 4);
                foreach (KeyValuePair<uint, byte[]> seite in seiten)
                {
                    byte[] klein = Zusammen(seite.Value);
                    ziel.Write(BitConverter.GetBytes(seite.Key), 0, 4);
                    ziel.Write(BitConverter.GetBytes(farben[seite.Key]), 0, 4);
                    ziel.Write(BitConverter.GetBytes(klein.Length), 0, 4);
                    ziel.Write(klein, 0, klein.Length);
                }
                return ziel.ToArray();
            }
        }

        static byte[] Zusammen(byte[] d)
        {
            using (var ziel = new MemoryStream())
            {
                int i = 0;
                while (i < d.Length)
                {
                    int j = i;
                    while (j + 1 < d.Length && d[j + 1] == d[i] && j - i < 127) j++;
                    if (j > i)
                    {
                        ziel.WriteByte((byte)(257 - (j - i + 1)));
                        ziel.WriteByte(d[i]);
                        i = j + 1;
                        continue;
                    }
                    j = i + 1;
                    while (j < d.Length && j - i < 128 && !(j + 1 < d.Length && d[j] == d[j + 1])) j++;
                    ziel.WriteByte((byte)(j - i - 1));
                    ziel.Write(d, i, j - i);
                    i = j;
                }
                return ziel.ToArray();
            }
        }

        static Archiv Lesen(string pfad)
        {
            var archiv = new Archiv();
            using (ZipArchive zip = ZipFile.OpenRead(pfad))
            {
                foreach (byte[] d in Teile(zip, ".PRM")) Tabellen(d, archiv.Tabellen);
                if (archiv.Tabellen.Count == 0) return null;
                foreach (byte[] d in Teile(zip, ".TEX")) Bilder(d, archiv.Bilder);
                foreach (byte[] d in Teile(zip, ".ZGF")) Schriftarten(Auspacken(d), archiv.Arten);
            }
            return archiv;
        }

        static void Auswerten(Archiv archiv, Dictionary<uint, byte[]> seiten, Dictionary<uint, uint> farben, List<TrueType> schriftarten)
        {
            foreach (Tabelle tabelle in archiv.Tabellen)
            {
                TrueType art = null;
                bool gewaehlt = false;
                var jeBild = new SortedDictionary<int, List<Buchstabe>>();
                foreach (Buchstabe b in tabelle.Alle)
                {
                    if (!jeBild.ContainsKey(b.Bild)) jeBild[b.Bild] = new List<Buchstabe>();
                    jeBild[b.Bild].Add(b);
                }
                foreach (KeyValuePair<int, List<Buchstabe>> paar in jeBild)
                {
                    Bild bild;
                    if (!archiv.Bilder.TryGetValue(paar.Key, out bild)) continue;
                    uint schluessel = Schluessel(bild.Alpha);
                    if (seiten.ContainsKey(schluessel)) continue;
                    if (!gewaehlt) art = Waehlen(schriftarten, tabelle, archiv.Bilder);
                    gewaehlt = true;
                    seiten[schluessel] = Zeichnen(art, bild, paar.Value, tabelle.Groesse);
                    farben[schluessel] = bild.Farbe;
                }
            }
        }

        static IEnumerable<byte[]> Teile(ZipArchive zip, string endung)
        {
            foreach (ZipArchiveEntry teil in zip.Entries)
            {
                if (!teil.FullName.EndsWith(endung, StringComparison.OrdinalIgnoreCase)) continue;
                using (Stream von = teil.Open())
                using (var nach = new MemoryStream())
                {
                    von.CopyTo(nach);
                    yield return nach.ToArray();
                }
            }
        }

        static byte[] Auspacken(byte[] d)
        {
            using (var von = new DeflateStream(new MemoryStream(d, 9, d.Length - 9), CompressionMode.Decompress))
            using (var nach = new MemoryStream())
            {
                von.CopyTo(nach);
                return nach.ToArray();
            }
        }

        static int Zahl(byte[] d, int ort) { return BitConverter.ToInt32(d, ort); }

        static void Tabellen(byte[] d, List<Tabelle> tabellen)
        {
            for (int p = 0; p + 32 <= d.Length; p += 4)
            {
                if (d[p] != 1 || d[p + 4] != 8 || Zahl(d, p) != 1 || Zahl(d, p + 4) != 8 || Zahl(d, p + 12) != 0x3F800000) continue;
                int groesse = Zahl(d, p + 8), anzahl = Zahl(d, p + 16), paare = Zahl(d, p + 24), seiten = Zahl(d, p + 28);
                if (groesse < 4 || groesse > 128 || anzahl < 1 || anzahl > 4096 || seiten < 1 || seiten > 64 || paare < 0) continue;
                if (p + 32 + 20L * anzahl + 8L * paare > d.Length) continue;
                var tabelle = new Tabelle { Groesse = groesse };
                for (int i = 0; i < anzahl; i++)
                {
                    int r = p + 32 + 20 * i, bild = Zahl(d, r + 4);
                    var b = new Buchstabe { Code = Zahl(d, r), Bild = bild & 0x7FF, X = d[r + 8] - 0x80, Y = d[r + 9] - 0x80, B = d[r + 12], H = d[r + 13] };
                    if ((bild & ~0x7FF) != 0x800 || d[r + 10] - 0x80 - b.X != b.B || d[r + 11] - 0x80 - b.Y != b.H || b.X < 0 || b.Y < 0) break;
                    tabelle.Alle.Add(b);
                }
                if (tabelle.Alle.Count == anzahl) tabellen.Add(tabelle);
            }
        }

        static void Bilder(byte[] d, Dictionary<int, Bild> bilder)
        {
            int liste = Zahl(d, 0);
            for (int i = 0; i < 2048; i++)
            {
                int p = Zahl(d, liste + 4 * i);
                if (p == 0) continue;
                if (p < 0 || p + 36 > d.Length) throw new InvalidDataException();
                int breite = BitConverter.ToUInt16(d, p + 18), hoehe = BitConverter.ToUInt16(d, p + 16), stufen = Zahl(d, p + 20), q = p + 36;
                if (d[p + 7] != 'P' || d[p + 6] != 'A' || d[p + 5] != 'L' || breite != Seite || hoehe != Seite) continue;
                int ende = Array.IndexOf(d, (byte)0, q);
                string name = Encoding.ASCII.GetString(d, q, ende - q);
                if (!name.StartsWith("Fonts\\", StringComparison.OrdinalIgnoreCase)) continue;
                q = ende + 1;
                int punkte = q + 4;
                if (stufen < 1 || Zahl(d, q) < Seite * Seite) continue;
                for (int m = 0; m < stufen; m++) q += 4 + Zahl(d, q);
                int anzahl = Zahl(d, q);
                var bild = new Bild { Alpha = new byte[Seite * Seite], Farbe = anzahl > 0 ? (uint)Zahl(d, q + 4) & 0xFFFFFF : 0xFFFFFF };
                for (int k = 0; k < anzahl; k++) if (((uint)Zahl(d, q + 4 + 4 * k) & 0xFFFFFF) != bild.Farbe) { bild.Farbe = 0xFFFFFF; break; }
                for (int k = 0; k < bild.Alpha.Length; k++) bild.Alpha[k] = (byte)(d[q + 4 + 4 * d[punkte + k] + 3] >> 4);
                foreach (byte a in bild.Alpha) bild.Deckt = Math.Max(bild.Deckt, a);
                bilder[Zahl(d, p + 12)] = bild;
            }
        }

        static uint Schluessel(byte[] alpha)
        {
            uint h = 0x811C9DC5;
            foreach (byte b in alpha) h = unchecked((h ^ b) * 0x01000193);
            return h;
        }

        static int Gross16(byte[] d, int ort) { return d[ort] << 8 | d[ort + 1]; }
        static int Klein16(byte[] d, int ort) { return (short)(d[ort] << 8 | d[ort + 1]); }
        static int Gross32(byte[] d, int ort) { return d[ort] << 24 | d[ort + 1] << 16 | d[ort + 2] << 8 | d[ort + 3]; }

        static void Schriftarten(byte[] d, List<TrueType> arten)
        {
            for (int p = 0; p + 12 < d.Length; p++)
            {
                if (d[p] != 0 || d[p + 1] != 1 || d[p + 2] != 0 || d[p + 3] != 0) continue;
                int anzahl = Gross16(d, p + 4);
                if (anzahl < 4 || anzahl > 64 || p + 12 + 16 * anzahl > d.Length) continue;
                var stellen = new Dictionary<string, int>();
                long ende = 0;
                for (int i = 0; i < anzahl; i++)
                {
                    int r = p + 12 + 16 * i;
                    stellen[Encoding.ASCII.GetString(d, r, 4)] = Gross32(d, r + 8);
                    ende = Math.Max(ende, (long)(uint)Gross32(d, r + 8) + (uint)Gross32(d, r + 12));
                }
                if (!stellen.ContainsKey("glyf") || !stellen.ContainsKey("cmap") || !stellen.ContainsKey("loca") || !stellen.ContainsKey("head") || !stellen.ContainsKey("maxp") || p + ende > d.Length) continue;
                var inhalt = new byte[ende];
                Array.Copy(d, p, inhalt, 0, inhalt.Length);
                arten.Add(new TrueType(inhalt, stellen));
                p += inhalt.Length - 1;
            }
        }

        class TrueType
        {
            readonly byte[] d;
            readonly int loca, glyf, anzahl;
            readonly bool lang;
            readonly Dictionary<int, int> nummern = new Dictionary<int, int>();
            public readonly double Einheiten;

            public TrueType(byte[] inhalt, Dictionary<string, int> stellen)
            {
                d = inhalt;
                loca = stellen["loca"];
                glyf = stellen["glyf"];
                Einheiten = Gross16(d, stellen["head"] + 18);
                lang = Klein16(d, stellen["head"] + 50) == 1;
                anzahl = Gross16(d, stellen["maxp"] + 4);
                NummernLesen(stellen["cmap"]);
            }

            public bool Gleich(TrueType andere)
            {
                if (andere.d.Length != d.Length) return false;
                for (int i = 0; i < d.Length; i++) if (andere.d[i] != d[i]) return false;
                return true;
            }

            public int Nummer(int zeichen)
            {
                int n;
                return nummern.TryGetValue(zeichen, out n) ? n : 0;
            }

            void NummernLesen(int cmap)
            {
                int p = -1, rang = 99, teile = Gross16(d, cmap + 2);
                int[] folge = { 0x30001, 0x30000, 3, 1, 0 };
                for (int i = 0; i < teile; i++)
                {
                    int r = cmap + 4 + 8 * i, ort = cmap + Gross32(d, r + 4), welche = Array.IndexOf(folge, Gross32(d, r));
                    if (welche >= 0 && welche < rang && Gross16(d, ort) == 4) { rang = welche; p = ort; }
                }
                if (p < 0) return;
                int stuecke2 = Gross16(d, p + 6);
                for (int i = 0; i < stuecke2; i += 2)
                {
                    int bis = Gross16(d, p + 14 + i), von = Gross16(d, p + 16 + stuecke2 + i), plus = Gross16(d, p + 16 + 2 * stuecke2 + i);
                    int stelle = p + 16 + 3 * stuecke2 + i, weiter = Gross16(d, stelle);
                    for (int z = von; z <= bis && z != 0xFFFF; z++)
                    {
                        int n = weiter == 0 ? z : Gross16(d, stelle + weiter + 2 * (z - von));
                        if (n != 0 || weiter == 0) n = (n + plus) & 0xFFFF;
                        if (n != 0) nummern[z] = n;
                    }
                }
            }

            public List<List<Punkt>> Umrisse(int nummer, int tiefe)
            {
                var alle = new List<List<Punkt>>();
                if (tiefe > 8 || nummer < 0 || nummer >= anzahl) return alle;
                int a = lang ? Gross32(d, loca + 4 * nummer) : 2 * Gross16(d, loca + 2 * nummer);
                int b = lang ? Gross32(d, loca + 4 * nummer + 4) : 2 * Gross16(d, loca + 2 * nummer + 2);
                if (b <= a) return alle;
                int p = glyf + a, umrisse = Klein16(d, p);
                if (umrisse >= 0) { Einfach(p, umrisse, alle); return alle; }

                int q = p + 10, art;
                do
                {
                    art = Gross16(d, q);
                    int teil = Gross16(d, q + 2);
                    double dx = 0, dy = 0, xx = 1, xy = 0, yx = 0, yy = 1;
                    q += 4;
                    if ((art & 1) != 0) { dx = Klein16(d, q); dy = Klein16(d, q + 2); q += 4; }
                    else { dx = (sbyte)d[q]; dy = (sbyte)d[q + 1]; q += 2; }
                    if ((art & 2) == 0) dx = dy = 0;
                    if ((art & 0x08) != 0) { xx = yy = Klein16(d, q) / 16384.0; q += 2; }
                    else if ((art & 0x40) != 0) { xx = Klein16(d, q) / 16384.0; yy = Klein16(d, q + 2) / 16384.0; q += 4; }
                    else if ((art & 0x80) != 0) { xx = Klein16(d, q) / 16384.0; xy = Klein16(d, q + 2) / 16384.0; yx = Klein16(d, q + 4) / 16384.0; yy = Klein16(d, q + 6) / 16384.0; q += 8; }
                    foreach (List<Punkt> umriss in Umrisse(teil, tiefe + 1))
                        alle.Add(umriss.ConvertAll(k => new Punkt { X = xx * k.X + yx * k.Y + dx, Y = xy * k.X + yy * k.Y + dy, Auf = k.Auf }));
                } while ((art & 0x20) != 0);
                return alle;
            }

            void Einfach(int p, int umrisse, List<List<Punkt>> alle)
            {
                if (umrisse == 0) return;
                int punkte = Gross16(d, p + 10 + 2 * (umrisse - 1)) + 1, q = p + 10 + 2 * umrisse;
                q += 2 + Gross16(d, q);
                var art = new byte[punkte];
                for (int i = 0; i < punkte; i++)
                {
                    art[i] = d[q++];
                    if ((art[i] & 8) == 0) continue;
                    byte gleich = art[i];
                    for (int n = d[q++]; n > 0 && i + 1 < punkte; n--) art[++i] = gleich;
                }
                var ort = new Punkt[punkte];
                for (int achse = 0; achse < 2; achse++)
                {
                    int kurz = achse == 0 ? 2 : 4, selbe = achse == 0 ? 16 : 32, wert = 0;
                    for (int i = 0; i < punkte; i++)
                    {
                        if ((art[i] & kurz) != 0) wert += (art[i] & selbe) != 0 ? d[q++] : -d[q++];
                        else if ((art[i] & selbe) == 0) { wert += Klein16(d, q); q += 2; }
                        if (achse == 0) ort[i].X = wert; else ort[i].Y = wert;
                        ort[i].Auf = (art[i] & 1) != 0;
                    }
                }
                for (int u = 0, von = 0; u < umrisse; u++)
                {
                    int bis = Gross16(d, p + 10 + 2 * u);
                    var umriss = new List<Punkt>();
                    for (; von <= bis; von++) umriss.Add(ort[von]);
                    alle.Add(umriss);
                }
            }
        }

        static Punkt Mitte(Punkt a, Punkt b) { return new Punkt { X = (a.X + b.X) / 2, Y = (a.Y + b.Y) / 2, Auf = true }; }

        static List<Punkt> Gerade(List<Punkt> umriss)
        {
            var aus = new List<Punkt>();
            if (umriss.Count < 2) return aus;
            int anfang = umriss.FindIndex(p => p.Auf);
            var alle = new List<Punkt>();
            if (anfang < 0) { alle.Add(Mitte(umriss[0], umriss[1])); anfang = 1; }
            for (int i = 0; i < umriss.Count; i++) alle.Add(umriss[(anfang + i) % umriss.Count]);
            alle.Add(alle[0]);
            Punkt hier = alle[0], zug = hier;
            bool gezogen = false;
            aus.Add(hier);
            for (int i = 1; i < alle.Count; i++)
            {
                Punkt p = alle[i];
                if (p.Auf && !gezogen) aus.Add(p);
                if (gezogen) Bogen(aus, hier, zug, p.Auf ? p : Mitte(zug, p));
                if (p.Auf) hier = p;
                else if (gezogen) hier = Mitte(zug, p);
                gezogen = !p.Auf;
                zug = p;
            }
            return aus;
        }

        static void Bogen(List<Punkt> aus, Punkt a, Punkt zug, Punkt b)
        {
            for (int i = 1; i <= 8; i++)
            {
                double t = i / 8.0, u = 1 - t;
                aus.Add(new Punkt { X = u * u * a.X + 2 * u * t * zug.X + t * t * b.X, Y = u * u * a.Y + 2 * u * t * zug.Y + t * t * b.Y });
            }
        }

        static double[] Fuellen(List<List<Punkt>> formen, double ox, double oy, double mal, int breite, int hoehe)
        {
            var kanten = new List<Kante>();
            foreach (List<Punkt> form in formen)
                for (int i = 0; i < form.Count; i++)
                {
                    Punkt a = form[i], b = form[(i + 1) % form.Count];
                    double x0 = ox + a.X * mal, y0 = oy - a.Y * mal, x1 = ox + b.X * mal, y1 = oy - b.Y * mal;
                    if (y0 == y1) continue;
                    kanten.Add(y1 > y0 ? new Kante { Y0 = y0, Y1 = y1, X = x0, Schritt = (x1 - x0) / (y1 - y0), Richtung = 1 }
                        : new Kante { Y0 = y1, Y1 = y0, X = x1, Schritt = (x1 - x0) / (y1 - y0), Richtung = -1 });
                }
            var bedeckt = new double[breite * hoehe];
            var treffer = new List<KeyValuePair<double, int>>();
            for (int zeile = 0; zeile < hoehe * 8; zeile++)
            {
                double y = (zeile + 0.5) / 8;
                treffer.Clear();
                foreach (Kante k in kanten)
                    if (k.Y0 <= y && k.Y1 > y) treffer.Add(new KeyValuePair<double, int>(k.X + (y - k.Y0) * k.Schritt, k.Richtung));
                treffer.Sort((a, b) => a.Key.CompareTo(b.Key));
                int innen = 0, von = zeile / 8 * breite;
                for (int i = 0; i + 1 < treffer.Count; i++)
                {
                    innen += treffer[i].Value;
                    if (innen == 0) continue;
                    double links = Math.Max(treffer[i].Key, 0), rechts = Math.Min(treffer[i + 1].Key, breite);
                    for (int x = (int)links; x < rechts; x++) bedeckt[von + x] += (Math.Min(rechts, x + 1) - Math.Max(links, x)) / 8;
                }
            }
            for (int i = 0; i < bedeckt.Length; i++) if (bedeckt[i] > 1) bedeckt[i] = 1;
            return bedeckt;
        }

        static bool Schwerpunkt(double[] w, int breite, int hoehe, out double x, out double y)
        {
            double summe = 0;
            x = y = 0;
            for (int i = 0; i < w.Length; i++)
            {
                summe += w[i];
                x += w[i] * (i % breite + 0.5);
                y += w[i] * (i / breite + 0.5);
            }
            if (summe == 0) return false;
            x /= summe;
            y /= summe;
            return true;
        }

        static double Fehler(double[] neu, double[] alt, int breite, int hoehe, int mal)
        {
            double fehler = 0;
            for (int y = 0; y < hoehe; y++)
                for (int x = 0; x < breite; x++)
                {
                    double s = 0;
                    for (int k = 0; k < mal * mal; k++) s += neu[(y * mal + k / mal) * breite * mal + x * mal + k % mal];
                    fehler += Math.Abs(s / (mal * mal) - alt[y * breite + x]);
                }
            return fehler / alt.Length;
        }

        static double[] Buchstaben(TrueType art, int nummer, double groesse, int mal, Buchstabe b, double[] alt, out double fehler)
        {
            int breite = b.B * mal, hoehe = b.H * mal;
            double s = groesse / art.Einheiten * mal, links = 1e9, rechts = -1e9, unten = 1e9, oben = -1e9, x, y, ax, ay;
            List<List<Punkt>> formen = art.Umrisse(nummer, 0).ConvertAll(u => Gerade(u));
            foreach (List<Punkt> form in formen)
                foreach (Punkt p in form)
                {
                    links = Math.Min(links, p.X); rechts = Math.Max(rechts, p.X);
                    unten = Math.Min(unten, p.Y); oben = Math.Max(oben, p.Y);
                }
            var neu = new double[breite * hoehe];
            if (links <= rechts)
            {
                double ox = (breite - (rechts - links) * s) / 2 - links * s, oy = (hoehe - (oben - unten) * s) / 2 + oben * s;
                bool gab = Schwerpunkt(alt, b.B, b.H, out ax, out ay);
                for (int i = 0; i < 2; i++)
                {
                    neu = Fuellen(formen, ox, oy, s, breite, hoehe);
                    if (!gab || !Schwerpunkt(neu, breite, hoehe, out x, out y)) break;
                    double dx = ax * mal - x, dy = ay * mal - y;
                    if (Math.Abs(dx) < 0.25 && Math.Abs(dy) < 0.25) break;
                    ox += dx;
                    oy += dy;
                }
            }
            fehler = Fehler(neu, alt, b.B, b.H, mal);
            return neu;
        }

        static double[] Vergroessern(Buchstabe b, double[] alt)
        {
            int breite = b.B * Mal, hoehe = b.H * Mal;
            var neu = new double[breite * hoehe];
            for (int y = 0; y < hoehe; y++)
                for (int x = 0; x < breite; x++)
                {
                    double fx = Math.Min(Math.Max((x + 0.5) / Mal - 0.5, 0), b.B - 1), fy = Math.Min(Math.Max((y + 0.5) / Mal - 0.5, 0), b.H - 1);
                    int x0 = (int)fx, y0 = (int)fy, x1 = Math.Min(x0 + 1, b.B - 1), y1 = Math.Min(y0 + 1, b.H - 1);
                    double tx = fx - x0, ty = fy - y0;
                    neu[y * breite + x] = (alt[y0 * b.B + x0] * (1 - tx) + alt[y0 * b.B + x1] * tx) * (1 - ty) + (alt[y1 * b.B + x0] * (1 - tx) + alt[y1 * b.B + x1] * tx) * ty;
                }
            return neu;
        }

        static bool Passt(Buchstabe b) { return b.B > 0 && b.H > 0 && b.X + b.B <= Seite && b.Y + b.H <= Seite; }

        static double[] Vorher(Bild bild, Buchstabe b)
        {
            var alt = new double[b.B * b.H];
            for (int i = 0; i < alt.Length; i++) alt[i] = bild.Alpha[(b.Y + i / b.B) * Seite + b.X + i % b.B] / (double)bild.Deckt;
            return alt;
        }

        static TrueType Waehlen(List<TrueType> arten, Tabelle tabelle, Dictionary<int, Bild> bilder)
        {
            List<Buchstabe> probe = tabelle.Alle.FindAll(b => Passt(b) && bilder.ContainsKey(b.Bild));
            probe.Sort((a, b) => (b.B * b.H).CompareTo(a.B * a.H));
            if (probe.Count > 24) probe.RemoveRange(24, probe.Count - 24);
            TrueType beste = null;
            double wenigster = 0.10;
            int meiste = -1;
            foreach (TrueType art in arten)
            {
                double summe = 0, fehler;
                foreach (Buchstabe b in probe)
                {
                    int nummer = art.Nummer(b.Code);
                    if (nummer == 0) fehler = 1;
                    else Buchstaben(art, nummer, tabelle.Groesse, 1, b, Vorher(bilder[b.Bild], b), out fehler);
                    summe += fehler;
                }
                int gibt = tabelle.Alle.FindAll(b => art.Nummer(b.Code) != 0).Count;
                if (probe.Count == 0) continue;
                summe /= probe.Count;
                if (summe > wenigster + 1e-6 || (summe > wenigster - 1e-6 && gibt <= meiste)) continue;
                wenigster = summe;
                meiste = gibt;
                beste = art;
            }
            return beste;
        }

        static byte[] Zeichnen(TrueType art, Bild bild, List<Buchstabe> buchstaben, int groesse)
        {
            var seite = new byte[Seite * Mal * Seite * Mal];
            foreach (Buchstabe b in buchstaben)
            {
                if (!Passt(b)) continue;
                double[] alt = Vorher(bild, b), neu = null;
                double fehler = 1;
                int nummer = art == null ? 0 : art.Nummer(b.Code), breite = b.B * Mal;
                if (nummer != 0) neu = Buchstaben(art, nummer, groesse, Mal, b, alt, out fehler);
                if (fehler > 0.15) neu = Vergroessern(b, alt);
                for (int i = 0; i < neu.Length; i++)
                {
                    int ort = (b.Y * Mal + i / breite) * Seite * Mal + b.X * Mal + i % breite;
                    seite[ort] = Math.Max(seite[ort], (byte)(neu[i] * 17 * bild.Deckt + 0.5));
                }
            }
            return seite;
        }
    }
}
