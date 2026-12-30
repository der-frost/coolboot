using System;
using System.Collections.Generic;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Imaging;
using System.IO;
using System.Runtime.InteropServices;
using System.Windows.Forms;

namespace DxwndAlternative
{
    abstract class Malknopf : CheckBox
    {
        protected readonly DunklesFenster Fenster;
        protected bool Beruehrt;

        protected Malknopf(DunklesFenster fenster, AccessibleRole rolle)
        {
            Fenster = fenster;
            AccessibleRole = rolle;
            AutoCheck = false;
            AutoSize = false;
            UseMnemonic = false;
            SetStyle(ControlStyles.UserPaint | ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer
                | ControlStyles.SupportsTransparentBackColor | ControlStyles.ResizeRedraw, true);
            SetStyle(ControlStyles.Opaque, false);
            BackColor = Color.Transparent;
        }

        protected abstract void Malen(Graphics g);

        protected override void OnPaint(PaintEventArgs e)
        {
            e.Graphics.SmoothingMode = SmoothingMode.AntiAlias;
            e.Graphics.PixelOffsetMode = PixelOffsetMode.Half;
            Malen(e.Graphics);
            if (Focused && ShowFocusCues) Dunkel.Umranden(e.Graphics, ClientRectangle, Fenster.S(Dunkel.Ecke), Dunkel.Text, Fenster.S(2));
        }

        protected override void OnMouseEnter(EventArgs e) { Beruehrt = true; Invalidate(); base.OnMouseEnter(e); }
        protected override void OnMouseLeave(EventArgs e) { Beruehrt = false; Invalidate(); base.OnMouseLeave(e); }

        protected override void OnKeyDown(KeyEventArgs e)
        {
            if (e.KeyCode == Keys.Enter) OnClick(EventArgs.Empty);
            base.OnKeyDown(e);
        }
    }

    class Startknopf : Malknopf
    {
        public Startknopf(DunklesFenster fenster, string spiel) : base(fenster, AccessibleRole.PushButton)
        {
            Text = Sprache.T("Starten", "Start");
            if (spiel != null) AccessibleName = Sprache.T(spiel + " starten", "Start " + spiel);
        }

        protected override void Malen(Graphics g)
        {
            Dunkel.Fuellen(g, ClientRectangle, Fenster.S(Dunkel.Ecke), !Enabled ? Dunkel.Still : Beruehrt ? Dunkel.AkzentBeruehrt : Dunkel.Akzent);
            TextRenderer.DrawText(g, Text, Font, ClientRectangle, Enabled ? Dunkel.AkzentText : Dunkel.Grau, TextFormatFlags.HorizontalCenter | TextFormatFlags.VerticalCenter | TextFormatFlags.NoPrefix);
        }
    }

    class Wegknopf : Malknopf
    {
        public Wegknopf(DunklesFenster fenster, string spiel) : base(fenster, AccessibleRole.PushButton)
        {
            AccessibleName = Sprache.T(spiel + " entfernen", "Remove " + spiel);
        }

        protected override void Malen(Graphics g)
        {
            Dunkel.Fuellen(g, ClientRectangle, Fenster.S(Dunkel.Ecke), Beruehrt ? Dunkel.Gefahr : Dunkel.Weg);
            float rand = Width * 0.325f, ende = Width - rand;
            using (var stift = new Pen(Beruehrt ? Dunkel.GefahrText : Dunkel.WegText, Fenster.S(3) / 2f) { StartCap = LineCap.Round, EndCap = LineCap.Round })
            {
                g.DrawLine(stift, rand, rand, ende, ende);
                g.DrawLine(stift, ende, rand, rand, ende);
            }
        }
    }

    class Plusknopf : Malknopf
    {
        public Plusknopf(DunklesFenster fenster, string spiel) : base(fenster, AccessibleRole.PushButton)
        {
            Text = Sprache.T("Einrichten", "Set up");
            AccessibleName = Sprache.T(spiel + " einrichten", "Set up " + spiel);
        }

        protected override void Malen(Graphics g)
        {
            using (var grund = new SolidBrush(Beruehrt ? Dunkel.Akzent : Dunkel.StillBeruehrt)) g.FillEllipse(grund, 0, 0, Width, Height);
            float mitte = Width / 2f, arm = Width * 0.2f;
            using (var stift = new Pen(Beruehrt ? Dunkel.AkzentText : Dunkel.Text, Fenster.S(2)) { StartCap = LineCap.Round, EndCap = LineCap.Round })
            {
                g.DrawLine(stift, mitte - arm, mitte, mitte + arm, mitte);
                g.DrawLine(stift, mitte, mitte - arm, mitte, mitte + arm);
            }
        }
    }

    class Feld : Malknopf
    {
        bool hell, gross;

        public Feld(DunklesFenster fenster) : base(fenster, AccessibleRole.PushButton) { }

        public bool Hell { set { hell = value; Invalidate(); } }

        public bool Gross
        {
            get { return gross; }
            set
            {
                gross = value;
                Font = DunklesFenster.Schrift(gross ? 18 : 14);
                Text = gross ? Sprache.T("Spiel hier reinziehen\noder klicken und aussuchen", "Drag a game in here\nor click to choose one")
                    : Sprache.T("Spiel hier reinziehen oder klicken", "Drag a game in here or click");
            }
        }

        protected override void Malen(Graphics g)
        {
            int ring = Fenster.S(Kachel.Ring);
            Rectangle platz = gross ? Rectangle.Inflate(ClientRectangle, -ring, -ring) : Kachel.Coverplatz(Fenster, Width);
            float ecke = Fenster.S(Dunkel.Ecke), dicke = Fenster.S(1);
            if (hell) Dunkel.Fuellen(g, platz, ecke, Dunkel.Akzent);
            using (GraphicsPath form = Dunkel.Rund(new RectangleF(platz.X + dicke / 2, platz.Y + dicke / 2, platz.Width - dicke, platz.Height - dicke), ecke))
            using (var stift = new Pen(hell || Beruehrt ? Dunkel.Akzent : Dunkel.Rand, dicke) { DashPattern = new float[] { 4, 3 } }) g.DrawPath(stift, form);

            const TextFormatFlags art = TextFormatFlags.HorizontalCenter | TextFormatFlags.WordBreak | TextFormatFlags.NoPrefix;
            platz.Inflate(-Fenster.S(10), 0);
            int hoehe = TextRenderer.MeasureText(g, Text, Font, platz.Size, art).Height;
            TextRenderer.DrawText(g, Text, Font, new Rectangle(platz.X, platz.Y + (platz.Height - hoehe) / 2, platz.Width, hoehe),
                hell ? Dunkel.AkzentText : Beruehrt ? Dunkel.Text : Dunkel.Nebentext, art);
        }
    }

    class Kachel : Control
    {
        public const int Ring = 4;

        public readonly Eintrag Spiel;
        public readonly Fund Fund;
        public bool Gesucht;
        readonly Hauptfenster fenster;
        readonly string name;
        string laden;
        readonly Wegknopf weg;
        readonly Startknopf starten;
        readonly Plusknopf plus;
        readonly ToolTip tipp = Dunkel.Tipp();
        const TextFormatFlags Namensart = TextFormatFlags.SingleLine | TextFormatFlags.NoPrefix | TextFormatFlags.NoPadding;
        readonly Font schrift = DunklesFenster.Schrift(13, true);
        Kachelbild bild;
        Bitmap passend;
        string[] zeilen = new string[0];
        int zeilenhoehe;
        Rectangle namensplatz;
        bool ausgewaehlt, da = true, eingerichtet, amNamen;

        public Kachel(Hauptfenster fenster, Fund fund) : this(fenster, new Eintrag { Exe = Path.Combine(fund.Ordner, fund.Nummer) }, fund) { }

        public Kachel(Hauptfenster fenster, Eintrag spiel, Fund fund = null)
        {
            this.fenster = fenster;
            Spiel = spiel;
            Fund = fund;
            name = fund != null ? fund.Name : Spieleliste.Anzeigename(spiel.Exe);
            Text = AccessibleName = name;
            AccessibleRole = AccessibleRole.ListItem;
            SetStyle(ControlStyles.UserPaint | ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer | ControlStyles.ResizeRedraw | ControlStyles.Selectable, true);
            BackColor = Dunkel.Hintergrund;
            TabStop = true;

            weg = new Wegknopf(fenster, name) { TabIndex = 1 };
            weg.Click += delegate { fenster.BeginInvoke((Action)delegate { if (fund != null) fenster.Ausblenden(fund); else fenster.Entfernen(spiel.Exe); }); };
            tipp.SetToolTip(weg, fund != null ? Sprache.T("Ausblenden", "Hide") : Sprache.T("Entfernen und im Spielordner alles zurücksetzen", "Remove and reset everything in the game folder"));
            if (fund != null) weg.AccessibleName = Sprache.T(name + " ausblenden", "Hide " + name);
            starten = new Startknopf(fenster, name) { Font = DunklesFenster.Schrift(14, true), Visible = false, TabStop = false };
            if (fund != null)
            {
                plus = new Plusknopf(fenster, name) { TabIndex = 0 };
                tipp.SetToolTip(plus, plus.Text);
                plus.Click += delegate { fenster.BeginInvoke((Action)delegate { fenster.Einrichten(fund); }); };
                Controls.Add(plus);
            }
            starten.Click += delegate { fenster.Starten(spiel); };
            foreach (Control c in new Control[] { weg, starten })
            {
                c.MouseEnter += delegate { Beruehrung(); };
                c.MouseLeave += delegate { Beruehrung(); };
                Controls.Add(c);
            }
        }

        public string Titel { get { return name; } }
        public string GanzerTitel { get { return laden == null ? name : name + " (" + laden + ")"; } }

        public string Laden
        {
            set
            {
                if (laden == value) return;
                laden = value;
                Text = AccessibleName = GanzerTitel;
                if (Width > 0) OnSizeChanged(EventArgs.Empty);
            }
        }

        public void Uebernehmen(Kachel alt)
        {
            if (alt == null || alt.bild == null) return;
            bild = alt.bild;
            alt.bild = null;
            Gesucht = true;
        }

        public static Rectangle Coverplatz(DunklesFenster fenster, int breite)
        {
            int ring = fenster.S(Ring), innen = breite - 2 * ring;
            return new Rectangle(ring, ring, innen, innen * 3 / 2);
        }

        public static int Hoehe(DunklesFenster fenster, int breite)
        {
            return Coverplatz(fenster, breite).Bottom + fenster.S(Ring);
        }

        int Breite(string text) { return TextRenderer.MeasureText(text, schrift, Size.Empty, Namensart).Width; }

        void NamenUmbrechen()
        {
            Rectangle platz = Coverplatz(fenster, Width);
            int rand = fenster.S(10), breite = platz.Width - 2 * rand - (Fund == null ? 0 : fenster.S(30));
            int ende = name.Length;
            while (ende > 0 && Breite(name.Substring(0, ende)) > breite) ende = name.LastIndexOf(' ', ende - 1);
            if (ende <= 0) ende = name.IndexOf(' ');
            zeilen = ende <= 0 || ende == name.Length ? new[] { name } : new[] { name.Substring(0, ende), name.Substring(ende + 1) };
            if (laden != null)
            {
                Array.Resize(ref zeilen, zeilen.Length + 1);
                zeilen[zeilen.Length - 1] = laden;
            }
            zeilenhoehe = TextRenderer.MeasureText("X", schrift, Size.Empty, Namensart).Height;
            int hoehe = zeilen.Length * zeilenhoehe;
            namensplatz = new Rectangle(platz.Left + rand, platz.Bottom - fenster.S(9) - hoehe, breite, hoehe);
        }
        public bool Ausgewaehlt
        {
            set { if (ausgewaehlt != value) { ausgewaehlt = value; Invalidate(); } }
        }

        public Kachelbild Bild
        {
            set
            {
                if (bild != null) bild.Dispose();
                bild = value;
                Verwerfen();
            }
        }

        void Verwerfen()
        {
            if (passend != null) passend.Dispose();
            passend = null;
            Invalidate(true);
        }

        public void Auffrischen()
        {
            if (Fund != null) return;
            bool vorher = da && eingerichtet, warDa = da;
            da = File.Exists(Spiel.Exe);
            eingerichtet = da && fenster.ModusVon(Spiel.Exe) != Modus.Keiner;
            if (da && !warDa) Gesucht = false;
            if (vorher != (da && eingerichtet)) Invalidate(true);
            Beruehrung();
        }

        void Beruehrung()
        {
            if (Fund != null) return;
            starten.Visible = eingerichtet && ClientRectangle.Contains(PointToClient(MousePosition));
        }

        protected override void OnMouseEnter(EventArgs e) { Beruehrung(); base.OnMouseEnter(e); }
        protected override void OnMouseLeave(EventArgs e) { Beruehrung(); base.OnMouseLeave(e); }

        protected override void OnMouseMove(MouseEventArgs e)
        {
            bool unten = e.Y >= namensplatz.Top;
            if (unten != amNamen) tipp.SetToolTip(this, !unten ? null : Fund != null ? Fund.Ordner : Spiel.Exe);
            amNamen = unten;
            base.OnMouseMove(e);
        }

        protected override void OnMouseDown(MouseEventArgs e) { Focus(); base.OnMouseDown(e); }
        protected override void OnClick(EventArgs e) { fenster.Waehlen(Spiel.Exe); base.OnClick(e); }
        protected override void OnGotFocus(EventArgs e) { Invalidate(); base.OnGotFocus(e); }
        protected override void OnLostFocus(EventArgs e) { Invalidate(); base.OnLostFocus(e); }

        protected override void OnKeyDown(KeyEventArgs e)
        {
            if (e.KeyCode == Keys.Enter || e.KeyCode == Keys.Space) fenster.Waehlen(Spiel.Exe);
            base.OnKeyDown(e);
        }

        protected override void OnSizeChanged(EventArgs e)
        {
            NamenUmbrechen();
            Rectangle platz = Coverplatz(fenster, Width);
            int rand = fenster.S(6), x = fenster.S(24), hoehe = fenster.S(34);
            weg.SetBounds(platz.Right - rand - x, platz.Top + rand, x, x);
            rand = fenster.S(8);
            starten.SetBounds(platz.Left + rand, namensplatz.Top - rand - hoehe, platz.Width - 2 * rand, hoehe);
            x = fenster.S(30);
            if (plus != null) plus.SetBounds(platz.Right - rand - x, platz.Bottom - rand - x, x, x);
            Verwerfen();
            base.OnSizeChanged(e);
        }

        protected override void OnPaint(PaintEventArgs e)
        {
            Graphics g = e.Graphics;
            Rectangle platz = Coverplatz(fenster, Width);
            if (platz.Width <= 0) return;
            float ecke = fenster.S(Dunkel.Ecke);
            if (passend == null) passend = Malen(platz.Size);
            g.DrawImageUnscaled(passend, platz.Location);

            g.SmoothingMode = SmoothingMode.AntiAlias;
            g.PixelOffsetMode = PixelOffsetMode.Half;
            if (!eingerichtet)
                using (var schleier = new SolidBrush(Color.FromArgb(170, BackColor))) g.FillRectangle(schleier, platz);

            var verlauf = new Rectangle(platz.Left, namensplatz.Top - fenster.S(32), platz.Width, platz.Bottom - namensplatz.Top + fenster.S(32));
            using (var dunkel = new LinearGradientBrush(new Rectangle(verlauf.X, verlauf.Y - 1, verlauf.Width, verlauf.Height + 2), Color.Black, Color.Black, LinearGradientMode.Vertical))
            {
                dunkel.InterpolationColors = new ColorBlend
                {
                    Colors = new[] { Color.FromArgb(0, Unten), Color.FromArgb(150, Unten), Color.FromArgb(215, Unten) },
                    Positions = new[] { 0f, (float)fenster.S(32) / verlauf.Height, 1f }
                };
                g.FillRectangle(dunkel, verlauf);
            }
            for (int i = 0; i < zeilen.Length; i++)
                TextRenderer.DrawText(g, zeilen[i], schrift, new Rectangle(namensplatz.X, namensplatz.Y + i * zeilenhoehe, namensplatz.Width, zeilenhoehe),
                    eingerichtet || Dunkel.Kontrast ? Dunkel.Text : Dunkel.Nebentext, Namensart | TextFormatFlags.EndEllipsis);

            Dunkel.EckenWeg(g, platz, ecke, BackColor);
            bool tastatur = Focused && ShowFocusCues;
            if (ausgewaehlt || tastatur)
                Dunkel.Umranden(g, new RectangleF(0, 0, Width, platz.Bottom + platz.Top), Dunkel.Ecke == 0 ? 0 : ecke + platz.Top, tastatur ? Dunkel.Text : Dunkel.Akzent, fenster.S(2));
        }

        static Color Unten { get { return Dunkel.Kontrast ? Dunkel.Hintergrund : Color.Black; } }
        Bitmap Malen(Size groesse)
        {
            var flaeche = new Bitmap(groesse.Width, groesse.Height, PixelFormat.Format32bppPArgb);
            using (Graphics g = Graphics.FromImage(flaeche))
            {
                g.Clear(Dunkel.Still);
                if (bild == null) return flaeche;
                g.InterpolationMode = InterpolationMode.HighQualityBicubic;
                g.PixelOffsetMode = PixelOffsetMode.HighQuality;
                Image was = bild.Bild;
                if (!bild.IstCover)
                {
                    g.DrawImage(was, (groesse.Width - was.Width) / 2, (groesse.Height - was.Height) / 2, was.Width, was.Height);
                    return flaeche;
                }
                float mal = Math.Max((float)groesse.Width / was.Width, (float)groesse.Height / was.Height);
                float breite = groesse.Width / mal, hoehe = groesse.Height / mal;
                using (var art = new ImageAttributes())
                {
                    art.SetWrapMode(WrapMode.TileFlipXY);
                    g.DrawImage(was, new Rectangle(Point.Empty, groesse), (was.Width - breite) / 2, (was.Height - hoehe) / 2, breite, hoehe, GraphicsUnit.Pixel, art);
                }
            }
            return flaeche;
        }

        protected override void Dispose(bool alles)
        {
            if (alles)
            {
                tipp.Dispose();
                if (bild != null) bild.Dispose();
                if (passend != null) passend.Dispose();
                schrift.Dispose();
            }
            base.Dispose(alles);
        }
    }

    class Kachelbild : IDisposable
    {
        public readonly Image Bild;
        public readonly bool IstCover;

        Kachelbild(Image bild, bool istCover)
        {
            Bild = bild;
            IstCover = istCover;
        }

        public void Dispose() { Bild.Dispose(); }

        [DllImport("user32", CharSet = CharSet.Unicode)] static extern int PrivateExtractIcons(string datei, int stelle, int breite, int hoehe, IntPtr[] symbole, int[] nummern, int anzahl, int art);
        [DllImport("user32")] static extern bool DestroyIcon(IntPtr symbol);

        public static Kachelbild Laden(string exe, int symbol, List<string> steamordner)
        {
            Kachelbild bild = Cover(() => Module.Cover(exe), () => Steam.CoverZu(exe) ?? Heroic.CoverZu(exe) ?? Gog.CoverZu(exe));
            if (bild != null) return bild;

            var symbole = new IntPtr[1];
            if (PrivateExtractIcons(exe, 0, symbol, symbol, symbole, new int[1], 1, 0) < 1 || symbole[0] == IntPtr.Zero) return null;
            try { using (Icon eins = Icon.FromHandle(symbole[0])) return new Kachelbild(eins.ToBitmap(), false); }
            finally { DestroyIcon(symbole[0]); }
        }

        public static Kachelbild Laden(Fund fund, List<string> steamordner)
        {
            return Cover(() => Module.CoverZuNummer(fund.Nummer), () => (fund.Quelle == null ? null : Heroic.CoverZu(fund.Ordner + "\\x") ?? Gog.CoverZu(fund.Ordner + "\\x")) ?? Steam.Cover(fund.Nummer, steamordner));
        }

        static Kachelbild Cover(Func<Stream> unseres, Func<string> vonSteam)
        {
            try
            {
                using (Stream eigenes = unseres())
                    if (eigenes != null)
                        using (Image cover = Image.FromStream(eigenes)) return new Kachelbild(new Bitmap(cover), true);
                string datei = vonSteam();
                if (datei != null)
                    using (var inhalt = Lesbar(File.ReadAllBytes(datei)))
                    using (Image cover = Image.FromStream(inhalt)) return new Kachelbild(new Bitmap(cover), true);
            }
            catch (IOException) { }
            catch (UnauthorizedAccessException) { }
            catch (ArgumentException) { }
            catch (ExternalException) { }
            catch (OutOfMemoryException) { }
            catch (NotSupportedException) { }
            catch (FormatException) { }
            return null;
        }

        static MemoryStream Lesbar(byte[] inhalt)
        {
            if (inhalt.Length < 12 || System.Text.Encoding.ASCII.GetString(inhalt, 0, 4) != "RIFF" || System.Text.Encoding.ASCII.GetString(inhalt, 8, 4) != "WEBP") return new MemoryStream(inhalt);
            return AusWebp(inhalt);
        }

        static MemoryStream AusWebp(byte[] inhalt)
        {
            var ziel = new MemoryStream();
            using (var quelle = new MemoryStream(inhalt))
            {
                var bild = System.Windows.Media.Imaging.BitmapDecoder.Create(quelle, System.Windows.Media.Imaging.BitmapCreateOptions.PreservePixelFormat, System.Windows.Media.Imaging.BitmapCacheOption.OnLoad);
                var schreiber = new System.Windows.Media.Imaging.BmpBitmapEncoder();
                schreiber.Frames.Add(bild.Frames[0]);
                schreiber.Save(ziel);
            }
            ziel.Position = 0;
            return ziel;
        }
    }

    class Regal : Panel
    {
        readonly DunklesFenster fenster;
        List<Control> reihe = new List<Control>();
        bool beimAnordnen;

        public bool Folgen;

        public Regal(DunklesFenster fenster)
        {
            this.fenster = fenster;
            AutoScroll = true;
            SetStyle(ControlStyles.OptimizedDoubleBuffer, true);
            Dunkel.Rollbalken(this);
        }

        public List<Control> Reihe
        {
            set
            {
                reihe = value;
                SuspendLayout();
                for (int i = Controls.Count - 1; i >= 0; i--) if (!reihe.Contains(Controls[i])) Controls.RemoveAt(i);
                for (int i = 0; i < reihe.Count; i++)
                {
                    reihe[i].TabIndex = i;
                    if (reihe[i].Parent != this) Controls.Add(reihe[i]);
                }
                ResumeLayout(false);
                PerformLayout();
            }
        }

        protected override Point ScrollToControl(Control teil)
        {
            return Folgen ? base.ScrollToControl(teil) : DisplayRectangle.Location;
        }

        protected override void OnLayout(LayoutEventArgs e)
        {
            if (!beimAnordnen)
            {
                beimAnordnen = true;
                try { Anordnen(); }
                finally { beimAnordnen = false; }
            }
            base.OnLayout(e);
        }

        void Anordnen()
        {
            int ring = fenster.S(Kachel.Ring), rand = Math.Max(fenster.S(20), SystemInformation.VerticalScrollBarWidth + ring), luft = fenster.S(16);
            int breite = Width - 2 * rand;
            if (breite <= 0 || reihe.Count == 0) return;

            int spalten = Math.Max(1, (breite + luft) / (fenster.S(140) + luft)), kachel, hoehe;
            if (reihe.Count == 1)
            {
                spalten = 1;
                kachel = breite + 2 * ring;
                hoehe = Math.Max(fenster.S(160), Height - ring);
            }
            else
            {
                kachel = (breite - (spalten - 1) * luft) / spalten + 2 * ring;
                hoehe = Kachel.Hoehe(fenster, kachel);
            }
            int zeilen = (reihe.Count + spalten - 1) / spalten, abstand = hoehe - 2 * ring + luft;
            AutoScrollMinSize = new Size(0, reihe.Count == 1 ? hoehe : zeilen * abstand + 2 * ring);
            for (int i = 0; i < reihe.Count; i++)
                reihe[i].SetBounds(rand - ring + i % spalten * (kachel - 2 * ring + luft) + AutoScrollPosition.X, i / spalten * abstand + AutoScrollPosition.Y, kachel, hoehe);
        }
    }

    class Wahlteil : Malknopf
    {
        public Wahlteil(DunklesFenster fenster, string text) : base(fenster, AccessibleRole.RadioButton)
        {
            Text = text;
            Font = DunklesFenster.Schrift(13);
        }

        protected override void Malen(Graphics g)
        {
            if (Checked) Dunkel.Fuellen(g, ClientRectangle, Fenster.S(Dunkel.Ecke) * 2 / 3f, Enabled ? Dunkel.Gewaehlt : Dunkel.Still);
            TextRenderer.DrawText(g, Text, Font, ClientRectangle, !Enabled ? Dunkel.Grau : Checked ? Dunkel.GewaehltText : Beruehrt ? Dunkel.Text : Dunkel.Nebentext,
                TextFormatFlags.HorizontalCenter | TextFormatFlags.VerticalCenter | TextFormatFlags.NoPrefix);
        }
    }

    class Schieber : Malknopf
    {
        const TextFormatFlags Art = TextFormatFlags.WordBreak | TextFormatFlags.NoPrefix | TextFormatFlags.NoPadding;
        readonly string zusatz;
        readonly Font klein = DunklesFenster.Schrift(12);
        public Func<string, bool> Stand;

        public Schieber(DunklesFenster fenster, string text, string zusatz) : base(fenster, AccessibleRole.CheckButton)
        {
            this.zusatz = zusatz;
            Text = text;
            Font = DunklesFenster.Schrift(14);
            AccessibleName = zusatz == null ? text : text + ", " + zusatz;
        }

        int Textbreite(int breite) { return breite - Fenster.S(36 + 12); }

        public int Hoehe(int breite)
        {
            var platz = new Size(Textbreite(breite), int.MaxValue);
            using (Graphics g = CreateGraphics())
                return Fenster.S(20) + TextRenderer.MeasureText(g, Text, Font, platz, Art).Height + (zusatz == null ? 0 : TextRenderer.MeasureText(g, zusatz, klein, platz, Art).Height);
        }

        protected override void Malen(Graphics g)
        {
            var platz = new Rectangle(0, Fenster.S(10), Textbreite(Width), Height - Fenster.S(10));
            TextRenderer.DrawText(g, Text, Font, platz, Dunkel.Text, Art);
            if (zusatz != null)
            {
                int oben = TextRenderer.MeasureText(g, Text, Font, platz.Size, Art).Height;
                platz.Y += oben;
                TextRenderer.DrawText(g, zusatz, klein, platz, Dunkel.Nebentext, Art);
            }

            int breite = Fenster.S(36), hoehe = Fenster.S(20), rand = Fenster.S(3), rund = hoehe - 2 * rand;
            var bahn = new Rectangle(Width - breite, (Height - hoehe) / 2, breite, hoehe);
            Dunkel.Fuellen(g, bahn, hoehe / 2f, Checked ? Beruehrt ? Dunkel.AkzentBeruehrt : Dunkel.Akzent : Beruehrt ? Dunkel.Rand : Dunkel.Aus);
            using (var pinsel = new SolidBrush(Checked ? Dunkel.AkzentText : Dunkel.AusKnopf))
                g.FillEllipse(pinsel, Checked ? bahn.Right - rand - rund : bahn.Left + rand, bahn.Top + rand, rund, rund);
        }

        protected override void Dispose(bool alles)
        {
            if (alles) klein.Dispose();
            base.Dispose(alles);
        }
    }

    class Klappe : Malknopf
    {
        public bool Offen;

        public Klappe(DunklesFenster fenster) : base(fenster, AccessibleRole.PushButton)
        {
            Text = Sprache.T("Hinweise", "Notes");
            Font = DunklesFenster.Schrift(14);
        }

        protected override void Malen(Graphics g)
        {
            using (var stift = new Pen(Dunkel.Aus, Fenster.S(1))) g.DrawLine(stift, 0, Fenster.S(1) / 2f, Width, Fenster.S(1) / 2f);
            TextRenderer.DrawText(g, Text, Font, ClientRectangle, Dunkel.Text, TextFormatFlags.VerticalCenter | TextFormatFlags.NoPrefix | TextFormatFlags.NoPadding);
            float x = Width - Fenster.S(6), y = Height / 2f, w = Fenster.S(4), h = Fenster.S(2) * (Offen ? -1 : 1);
            using (var stift = new Pen(Beruehrt ? Dunkel.Text : Dunkel.Nebentext, Fenster.S(3) / 2f) { StartCap = LineCap.Round, EndCap = LineCap.Round })
                g.DrawLines(stift, new[] { new PointF(x - w, y - h), new PointF(x, y + h), new PointF(x + w, y - h) });
        }
    }

    class Hinweisliste : Control
    {
        const TextFormatFlags Art = TextFormatFlags.WordBreak | TextFormatFlags.NoPrefix | TextFormatFlags.NoPadding;
        readonly DunklesFenster fenster;
        readonly Font klein = DunklesFenster.Schrift(13), kopf = DunklesFenster.Schrift(12, true);
        string[] tipps = new string[0], behoben = new string[0], neu = new string[0];

        public Hinweisliste(DunklesFenster fenster)
        {
            this.fenster = fenster;
            AccessibleRole = AccessibleRole.StaticText;
            TabStop = false;
            SetStyle(ControlStyles.UserPaint | ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer | ControlStyles.ResizeRedraw, true);
            SetStyle(ControlStyles.Selectable, false);
            BackColor = Dunkel.Seite;
        }

        public bool Leer { get { return tipps.Length + behoben.Length + neu.Length == 0; } }

        public void Setzen(string[] nurTipps) { tipps = nurTipps; Setzen(new string[0], new string[0]); }

        public void Setzen(string[] was, string[] dazu)
        {
            behoben = was;
            neu = dazu;
            var alles = new List<string>(tipps);
            alles.AddRange(behoben);
            alles.AddRange(neu);
            AccessibleName = string.Join(". ", alles.ToArray());
            Invalidate();
        }

        public int Hoehe(int breite)
        {
            using (Graphics g = CreateGraphics()) return Setzen(g, breite, false);
        }

        int Setzen(Graphics g, int breite, bool malen)
        {
            int y = 0, punkt = fenster.S(4), einzug = fenster.S(11);
            var listen = new[] { tipps, behoben, neu };
            var namen = new[] { null, Sprache.T("Behoben", "Fixed"), Sprache.T("Neu", "New") };
            for (int i = 0; i < listen.Length; i++)
            {
                if (listen[i].Length == 0) continue;
                if (namen[i] != null)
                {
                    y += fenster.S(8);
                    if (malen) TextRenderer.DrawText(g, namen[i], kopf, new Point(0, y), Dunkel.Akzent, Art);
                    y += TextRenderer.MeasureText(g, namen[i], kopf, Size.Empty, Art).Height + fenster.S(3);
                }
                foreach (string text in listen[i])
                {
                    int hoch = TextRenderer.MeasureText(g, text, klein, new Size(breite - einzug, int.MaxValue), Art).Height;
                    if (malen)
                    {
                        using (var pinsel = new SolidBrush(Dunkel.Rand)) g.FillEllipse(pinsel, 0, y + fenster.S(7), punkt, punkt);
                        TextRenderer.DrawText(g, text, klein, new Rectangle(einzug, y, breite - einzug, hoch), Dunkel.Nebentext, Art);
                    }
                    y += hoch + fenster.S(5);
                }
            }
            return y;
        }

        protected override void OnPaint(PaintEventArgs e) { Setzen(e.Graphics, Width, true); }

        protected override void Dispose(bool alles)
        {
            if (alles)
            {
                klein.Dispose();
                kopf.Dispose();
            }
            base.Dispose(alles);
        }
    }

    class Rollfeld : Panel
    {
        public bool Folgen;

        public Rollfeld()
        {
            AutoScroll = true;
            BackColor = Dunkel.Seite;
            SetStyle(ControlStyles.OptimizedDoubleBuffer, true);
            Dunkel.Rollbalken(this);
        }

        protected override Point ScrollToControl(Control teil)
        {
            return Folgen ? base.ScrollToControl(teil) : DisplayRectangle.Location;
        }
    }

    class Fundseite : Panel
    {
        readonly Hauptfenster fenster;
        readonly Label titel;
        readonly Startknopf einrichten;
        readonly LinkLabel unterstuetzte, lizenzen;
        Fund fund;

        public Fundseite(Hauptfenster fenster)
        {
            this.fenster = fenster;
            Dock = DockStyle.Fill;
            BackColor = Dunkel.Seite;
            titel = new Label { AutoSize = true, UseMnemonic = false, Font = DunklesFenster.Schrift(18, true) };
            einrichten = new Startknopf(fenster, null) { Text = Sprache.T("Einrichten", "Set up"), Font = DunklesFenster.Schrift(15, true) };
            einrichten.Click += delegate { Fund dieses = fund; fenster.BeginInvoke((Action)delegate { fenster.Einrichten(dieses); }); };
            unterstuetzte = fenster.Unterstuetzte();
            lizenzen = fenster.Lizenzen();
            Controls.AddRange(new Control[] { titel, einrichten, unterstuetzte, lizenzen });
        }

        public void Zeigen(Fund neu, string name)
        {
            fund = neu;
            titel.Text = AccessibleName = name;
            PerformLayout();
        }

        protected override void OnLayout(LayoutEventArgs e)
        {
            base.OnLayout(e);
            int rand = fenster.S(20), breite = Width - 2 * rand, unten = Height - fenster.S(14);
            titel.MaximumSize = new Size(breite + fenster.S(6), 0);
            titel.Location = new Point(rand - fenster.S(3), rand);
            einrichten.SetBounds(rand, rand + titel.PreferredSize.Height + fenster.S(14), breite, fenster.S(42));
            lizenzen.Location = new Point(Width - rand + fenster.S(3) - lizenzen.Width, unten - lizenzen.Height);
            unterstuetzte.Location = new Point(lizenzen.Left - fenster.S(18) - unterstuetzte.Width, unten - unterstuetzte.Height);
        }
    }

    class Seite : Panel
    {
        readonly Hauptfenster fenster;
        readonly ToolTip tipp = Dunkel.Tipp();
        readonly Label titel, hinweis, ratKopf, geteilt;
        public readonly Rollfeld Mitte = new Rollfeld { TabIndex = 10 };
        readonly Klappe klappe;
        readonly Fundseite fundseite;
        readonly Hinweisliste rat, punkte;
        readonly Startknopf starten;
        readonly Wahlteil alsFenster, alsVollbild, original, mitPatch;
        readonly List<Schieber> schalter = new List<Schieber>();
        readonly LinkLabel melden, unterstuetzte, lizenzen, patchSeite;
        readonly Druckknopf patch, patchWeg;
        Eintrag spiel;
        bool da;
        Modus modus;
        bool gepatcht, zwei, zeigtPatch, neben, schalterBleiben;

        public Seite(Hauptfenster fenster)
        {
            this.fenster = fenster;
            BackColor = Dunkel.Seite;
            SetStyle(ControlStyles.UserPaint | ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer, true);

            titel = new Label { AutoSize = true, UseMnemonic = false, Font = DunklesFenster.Schrift(18, true) };
            hinweis = new Label { AutoSize = true, UseMnemonic = false, UseCompatibleTextRendering = true, ForeColor = Dunkel.Nebentext, Font = DunklesFenster.Schrift(13) };
            rat = new Hinweisliste(fenster);
            ratKopf = new Label { AutoSize = true, UseMnemonic = false, Text = Sprache.T("Tipps", "Tips"), Font = DunklesFenster.Schrift(14) };
            klappe = new Klappe(fenster) { TabIndex = 90 };
            punkte = new Hinweisliste(fenster);
            klappe.Click += delegate
            {
                klappe.Offen = !klappe.Offen;
                klappe.Invalidate();
                PerformLayout();
            };
            starten = new Startknopf(fenster, null) { Font = DunklesFenster.Schrift(15, true) };
            starten.Click += delegate { fenster.Starten(spiel); };
            alsFenster = new Wahlteil(fenster, Sprache.T("Fenster", "Window")) { TabIndex = 3 };
            alsVollbild = new Wahlteil(fenster, Sprache.T("Vollbild-Fenster", "Borderless")) { TabIndex = 4 };
            tipp.SetToolTip(alsFenster, Sprache.T("Mit Rahmen, frei verschiebbar", "With a frame, move it anywhere"));
            tipp.SetToolTip(alsVollbild, Sprache.T("Ganzer Bildschirm, ohne Rahmen", "Whole screen, no frame"));
            alsFenster.Click += delegate { if (!alsFenster.Checked) fenster.Umstellen(spiel.Exe, Modus.Fenster); };
            alsVollbild.Click += delegate { if (!alsVollbild.Checked) fenster.Umstellen(spiel.Exe, Modus.Vollbild); };
            melden = fenster.Link(Sprache.T("Melden", "Report"), delegate { fenster.Melden(spiel.Exe); });
            tipp.SetToolTip(melden, Sprache.T("Sag uns, ob dieses Spiel läuft", "Tell us if this game works"));
            unterstuetzte = fenster.Unterstuetzte();
            tipp.SetToolTip(unterstuetzte, Sprache.T("Öffnet die Liste auf GitHub", "Opens the list on GitHub"));
            lizenzen = fenster.Lizenzen();
            patch = new Druckknopf { Font = DunklesFenster.Schrift(13), TabIndex = 5 };
            Dunkel.Faerben(patch);
            patch.Click += delegate { fenster.PatchHolen(spiel); };
            patchSeite = fenster.Link(Sprache.T("Seite auf GitHub", "GitHub page"), delegate { fenster.ImBrowser(EchoPatch.Seite(Path.GetDirectoryName(spiel.Exe))); });
            patchWeg = new Druckknopf { Font = DunklesFenster.Schrift(13), TabIndex = 6 };
            Dunkel.Faerben(patchWeg);
            patchWeg.Click += delegate { fenster.PatchEntfernen(spiel.Exe); };
            patchSeite.TabIndex = 7;
            original = new Wahlteil(fenster, "Original") { TabIndex = 1 };
            mitPatch = new Wahlteil(fenster, "EchoPatch") { TabIndex = 2 };
            original.Click += delegate { Umblaettern(false); };
            mitPatch.Click += delegate { Umblaettern(true); };
            geteilt = new Label { AutoSize = true, UseMnemonic = false, ForeColor = Dunkel.Nebentext, Font = DunklesFenster.Schrift(13) };
            Controls.AddRange(new Control[] { original, mitPatch, geteilt, patch, patchSeite, patchWeg });
            Mitte.Controls.AddRange(new Control[] { ratKopf, rat, klappe, punkte });
            Controls.AddRange(new Control[] { titel, hinweis, starten, alsFenster, alsVollbild, Mitte, melden, unterstuetzte, lizenzen });
            melden.TabIndex = 100;
            unterstuetzte.TabIndex = 101;
            lizenzen.TabIndex = 102;
            fundseite = new Fundseite(fenster) { Visible = false };
            Controls.Add(fundseite);
            fundseite.BringToFront();
        }

        public void Zeigen(Fund neu, string name)
        {
            fundseite.Zeigen(neu, name);
            fundseite.Visible = true;
        }

        void Umblaettern(bool patchseite)
        {
            if (zeigtPatch == patchseite) return;
            zeigtPatch = patchseite;
            Mitte.AutoScrollPosition = Point.Empty;
            Auffrischen();
        }

        public void Zeigen(Eintrag neu, string name)
        {
            fundseite.Visible = false;
            bool anderes = spiel == null || spiel.Exe != neu.Exe, vorher = gepatcht;
            if (spiel == null || spiel.AlsZeile() != neu.AlsZeile() || da != File.Exists(neu.Exe))
            {
                spiel = neu;
                SuspendLayout();
                tipp.SetToolTip(titel, neu.Exe);
                foreach (Schieber alt in schalter) alt.Dispose();
                schalter.Clear();
                Mitte.AutoScrollPosition = Point.Empty;
                klappe.Offen = false;
                SchalterAnlegen(Path.GetDirectoryName(neu.Exe));
                ResumeLayout(false);
            }
            titel.Text = AccessibleName = name;
            Auffrischen();
            if (!anderes && vorher == gepatcht) return;
            zeigtPatch = gepatcht;
            Auffrischen();
        }

        void SchalterAnlegen(string ordner)
        {
            Modul modul = Module.Zu(ordner);
            rat.Setzen(modul == null ? new string[0] : modul.Tipps);
            punkte.Setzen(modul == null ? new string[0] : modul.Behoben, modul == null ? new string[0] : modul.Neu);
            if (modul == null) return;
            string exe = spiel.Exe;
            foreach (Modulschalter einer in modul.Schalter)
            {
                string name = einer.Name;
                var neu = new Schieber(fenster, einer.Text, einer.Zusatz) { Stand = o => Kern.An(o, name), TabIndex = 10 + schalter.Count };
                neu.Click += delegate { fenster.Umlegen(exe, name, !neu.Checked); };
                if (einer.Hilfe != null) tipp.SetToolTip(neu, einer.Hilfe);
                schalter.Add(neu);
                Mitte.Controls.Add(neu);
            }
        }

        void Auffrischen()
        {
            string ordner = Path.GetDirectoryName(spiel.Exe);
            da = File.Exists(spiel.Exe);
            modus = da ? fenster.ModusVon(spiel.Exe) : Modus.Keiner;
            foreach (Schieber einer in schalter)
            {
                try { einer.Checked = da && einer.Stand(ordner); }
                catch (IOException) { }
                catch (UnauthorizedAccessException) { }
            }
            zwei = da && EchoPatch.Gilt(ordner);
            gepatcht = neben = schalterBleiben = false;
            if (zwei)
            {
                string fassung = null, titelPatch = EchoPatch.Titel(ordner);
                mitPatch.Text = titelPatch;
                patchWeg.Text = Sprache.T(titelPatch + " deinstallieren", "Uninstall " + titelPatch);
                geteilt.Text = Sprache.T("Geht nicht zusammen mit " + titelPatch + ".", "Doesn't work together with " + titelPatch + ".");
                try { fassung = EchoPatch.Eingebaut(ordner); }
                catch (IOException) { }
                catch (UnauthorizedAccessException) { }
                patch.Enabled = !fenster.Laedt;
                patch.Text = fenster.Laedt ? (fassung == null ? Sprache.T("Wird geladen …", "Downloading …") : Sprache.T("Wird geprüft …", "Checking …"))
                    : fassung == null ? Sprache.T(titelPatch + " installieren", "Install " + titelPatch) : Sprache.T("Auf Updates prüfen", "Check for updates");
                gepatcht = fassung != null;
                try { neben = gepatcht && EchoPatch.Neben(ordner); }
                catch (IOException) { }
                catch (UnauthorizedAccessException) { }
                bool umgangen = false;
                try { umgangen = gepatcht && EchoPatch.Umgangen(ordner); }
                catch (IOException) { }
                catch (UnauthorizedAccessException) { }
                Modul modul = Module.Zu(ordner);
                schalterBleiben = EchoPatch.SchalterBleiben(ordner);
                if (schalterBleiben) rat.Setzen(zeigtPatch ? new[] { Sprache.T("Fang ein neues Spiel an. Jede Version hat ihre eigenen Spielstände.", "Start a new game. Each version has its own saves.") }
                    : modul == null ? new string[0] : modul.Tipps);
                if ((!zeigtPatch || schalterBleiben) && modul != null) punkte.Setzen(modul.Behoben, modul.Neu);
                else if (neben) punkte.Setzen(new[] { Sprache.T("Alt+Tab geht nicht", "Alt+Tab doesn't work") },
                    new[] { Sprache.T("Maus beim Spielen im Bild, in Menüs frei", "Mouse stays in the picture while playing, free in menus"),
                        Sprache.T("Im Spiel ist Vollbild immer an, damit Alt+Tab geht. Fenster oder Vollbild-Fenster wählst du hier in coolboot.", "Fullscreen is always on in the game so that Alt+Tab works. You choose window or fullscreen window here in coolboot.") });
                else punkte.Setzen(new string[0], !umgangen ? new string[0] : new[]
                {
                    Sprache.T("In EchoPatch 6.0.0 ist \"AIFixes\" aus, sonst lässt sich nach dem Hauptmenü kein Spielstand mehr laden",
                        "\"AIFixes\" is off in EchoPatch 6.0.0, otherwise saves can't be loaded after returning to the main menu")
                });
                patchWeg.Enabled = !fenster.Laedt;
            }
            bool eigene = neben && zeigtPatch;
            Modus gewaehlt = gepatcht && (!eigene || modus == Modus.Ohne) ? EchoPatch.Vorher(spiel.Exe) : modus;
            if (gepatcht && gewaehlt == Modus.Keiner) gewaehlt = Kern.AbWerk;
            alsFenster.Checked = gewaehlt == Modus.Fenster;
            alsVollbild.Checked = gewaehlt == Modus.Vollbild;
            alsFenster.Enabled = alsVollbild.Enabled = !gepatcht || (eigene && !fenster.Laedt);
            original.Checked = !zeigtPatch;
            mitPatch.Checked = zeigtPatch;
            starten.Enabled = !zwei || zeigtPatch == gepatcht;
            hinweis.Text = !da ? Sprache.T("Nicht gefunden:\n", "Not found:\n") + spiel.Exe
                : modus == Modus.Keiner ? Sprache.T("Nicht mehr eingerichtet. Wähl die Darstellung noch mal aus.", "No longer set up. Choose Window or Borderless again.") : "";
            PerformLayout();
            Invalidate();
        }

        void Wahlplatz(Graphics g, Wahlteil links, Wahlteil rechts)
        {
            Dunkel.Fuellen(g, Rectangle.Inflate(Rectangle.Union(links.Bounds, rechts.Bounds), fenster.S(3), fenster.S(3)), fenster.S(Dunkel.Ecke), Dunkel.WahlGrund);
        }

        protected override void OnLayout(LayoutEventArgs e)
        {
            base.OnLayout(e);
            if (spiel == null) return;
            bool eingerichtet = modus != Modus.Keiner;
            int rand = fenster.S(20), breite = Width - 2 * rand, y = rand;
            foreach (Label text in new[] { titel, hinweis })
            {
                text.Visible = text.Text != "";
                text.MaximumSize = new Size(breite + fenster.S(6), 0);
                text.Location = new Point(rand - fenster.S(3), y);
                if (text.Text != "") y += text.PreferredSize.Height + fenster.S(14);
            }
            starten.Visible = eingerichtet;
            starten.SetBounds(rand, y, breite, fenster.S(42));
            if (eingerichtet) y += fenster.S(42 + 16);

            int luft = fenster.S(3), hoehe = fenster.S(32), links = breite * 2 / 5;
            bool patchseite = zwei && zeigtPatch, gesperrt = zwei && !zeigtPatch && gepatcht;
            original.Visible = mitPatch.Visible = zwei;
            if (zwei)
            {
                original.SetBounds(rand + luft, y + luft, breite / 2 - luft, hoehe);
                mitPatch.SetBounds(rand + breite / 2, y + luft, breite - breite / 2 - luft, hoehe);
                y += hoehe + 2 * luft + fenster.S(12);
            }
            alsFenster.Visible = alsVollbild.Visible = da && (!patchseite || neben);
            alsFenster.SetBounds(rand + luft, y + luft, links - luft, hoehe);
            alsVollbild.SetBounds(rand + links, y + luft, breite - links - luft, hoehe);
            if (!patchseite || neben) y += hoehe + 2 * luft + (patchseite ? fenster.S(12) : 0);
            geteilt.Visible = gesperrt;
            if (gesperrt)
            {
                y += fenster.S(12);
                geteilt.MaximumSize = new Size(breite + fenster.S(6), 0);
                geteilt.Location = new Point(rand - fenster.S(3), y);
                y += geteilt.PreferredSize.Height + fenster.S(10);
            }
            patch.Visible = patchSeite.Visible = patchseite;
            patch.SetBounds(rand, y, breite, fenster.S(34));
            if (patchseite) y += fenster.S(34 + 8);
            patchWeg.Visible = gepatcht && zwei;
            patchWeg.SetBounds(rand, y, breite, fenster.S(34));
            if (gepatcht && zwei) y += fenster.S(34 + 8);
            patchSeite.Location = new Point(rand - fenster.S(3), y);
            if (patchseite) y += patchSeite.Height + fenster.S(4);
            y += fenster.S(6);

            Mitte.SetBounds(0, y, Width, Math.Max(0, Height - fenster.S(44) - y));
            int oben = Mitte.AutoScrollPosition.Y;
            y = 0;
            bool mitSchaltern = eingerichtet && (gepatcht ? patchseite && schalterBleiben : !patchseite);
            foreach (Schieber einer in schalter)
            {
                einer.Visible = mitSchaltern;
                hoehe = einer.Hoehe(breite);
                einer.SetBounds(rand, y + oben, breite, hoehe);
                if (mitSchaltern) y += hoehe;
            }
            bool mitRat = eingerichtet && !rat.Leer && (!zeigtPatch || schalterBleiben);
            ratKopf.Visible = rat.Visible = mitRat;
            if (mitRat)
            {
                y += fenster.S(10);
                ratKopf.Location = new Point(rand - fenster.S(3), y + oben);
                y += ratKopf.PreferredSize.Height + fenster.S(4);
                hoehe = rat.Hoehe(breite);
                rat.SetBounds(rand, y + oben, breite, hoehe);
                y += hoehe;
            }
            bool mitPunkten = eingerichtet && !punkte.Leer;
            klappe.Visible = mitPunkten;
            punkte.Visible = mitPunkten && klappe.Offen;
            if (mitPunkten)
            {
                y += fenster.S(12);
                klappe.SetBounds(rand, y + oben, breite, fenster.S(38));
                y += fenster.S(38);
                if (klappe.Offen)
                {
                    hoehe = punkte.Hoehe(breite);
                    punkte.SetBounds(rand, y + oben, breite, hoehe);
                    y += hoehe;
                }
            }
            Mitte.AutoScrollMinSize = new Size(0, y);
            melden.Visible = eingerichtet;
            melden.Location = new Point(rand - fenster.S(3), Height - fenster.S(14) - melden.Height);
            lizenzen.Location = new Point(Width - rand + fenster.S(3) - lizenzen.Width, Height - fenster.S(14) - lizenzen.Height);
            unterstuetzte.Location = new Point((melden.Right + lizenzen.Left - unterstuetzte.Width) / 2, Height - fenster.S(14) - unterstuetzte.Height);
        }

        protected override void OnPaint(PaintEventArgs e)
        {
            base.OnPaint(e);
            if (!da) return;
            e.Graphics.SmoothingMode = SmoothingMode.AntiAlias;
            e.Graphics.PixelOffsetMode = PixelOffsetMode.Half;
            if (alsFenster.Visible) Wahlplatz(e.Graphics, alsFenster, alsVollbild);
            if (!zwei) return;
            Wahlplatz(e.Graphics, original, mitPatch);
            Dunkel.Umranden(e.Graphics, Rectangle.Inflate(Rectangle.Union(original.Bounds, mitPatch.Bounds), fenster.S(3), fenster.S(3)), fenster.S(Dunkel.Ecke), Dunkel.Akzent, fenster.S(2));
        }

        protected override void Dispose(bool alles)
        {
            if (alles) tipp.Dispose();
            base.Dispose(alles);
        }
    }
}
