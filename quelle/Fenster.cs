using System;
using System.Collections.Generic;
using System.ComponentModel;
using System.Diagnostics;
using System.Drawing;
using System.IO;
using System.Threading;
using System.Windows.Forms;

namespace DxwndAlternative
{
    class Hauptfenster : DunklesFenster
    {
        readonly Kern kern;
        readonly Spieleliste liste;
        readonly Regal regal;
        readonly Feld feld;
        readonly Seite seite;
        readonly TableLayoutPanel fuss;
        readonly Label meldung;
        readonly LinkLabel unterstuetzte, lizenzen;
        readonly FlowLayoutPanel kopf;
        readonly LinkLabel verstecktes;
        List<Kachel> kacheln = new List<Kachel>();
        List<Fund> gefunden = new List<Fund>();
        bool sucht, wenigerGesehen, nachgesehen;
        List<string> steam = new List<string>();
        readonly System.Windows.Forms.Timer uhr = new System.Windows.Forms.Timer { Interval = 5000 };

        public static Func<List<string>> Steamordner = () => new List<string>();

        string ausgewaehlt;
        string gestartet;
        DateTime gestartetUm;

        public Hauptfenster(Kern kern, Spieleliste liste, List<string> dateien)
        {
            this.kern = kern;
            this.liste = liste;
            Icon = Programm.Symbol();
            ShowIcon = true;
            Font = Schrift(14);
            ClientSize = new Size(S(940), S(594));
            MinimumSize = new Size(S(660), S(500));
            StartPosition = FormStartPosition.CenterScreen;
            AllowDrop = true;

            kopf = new FlowLayoutPanel { Dock = DockStyle.Top, Height = S(16), FlowDirection = FlowDirection.RightToLeft, WrapContents = false, Padding = new Padding(0, S(12), S(20), 0) };
            verstecktes = Link("", WiederZeigen);
            verstecktes.Visible = false;
            kopf.Controls.Add(verstecktes);

            feld = new Feld(this) { Gross = false };
            feld.Click += delegate { Aussuchen(); };
            regal = new Regal(this) { Dock = DockStyle.Fill };

            meldung = new Label { Dock = DockStyle.Fill, UseMnemonic = false, Margin = Padding.Empty, Font = Schrift(13) };
            unterstuetzte = Unterstuetzte();
            lizenzen = Lizenzen();
            unterstuetzte.Anchor = lizenzen.Anchor = AnchorStyles.Bottom | AnchorStyles.Right;
            unterstuetzte.Margin = new Padding(0, 0, S(18), 0);
            fuss = new TableLayoutPanel { Dock = DockStyle.Bottom, ColumnCount = 3, RowCount = 1, Padding = new Padding(S(17), S(8), S(17), S(12)) };
            fuss.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 100));
            fuss.ColumnStyles.Add(new ColumnStyle(SizeType.AutoSize));
            fuss.ColumnStyles.Add(new ColumnStyle(SizeType.AutoSize));
            fuss.RowStyles.Add(new RowStyle(SizeType.Percent, 100));
            fuss.Controls.Add(meldung, 0, 0);
            fuss.Controls.Add(unterstuetzte, 1, 0);
            fuss.Controls.Add(lizenzen, 2, 0);

            var links = new Panel { Dock = DockStyle.Fill, TabIndex = 0 };
            links.Controls.Add(regal);
            links.Controls.Add(fuss);
            links.Controls.Add(kopf);
            links.SizeChanged += delegate { FussAnpassen(); };
            kopf.TabIndex = 0;
            regal.TabIndex = 1;
            fuss.TabIndex = 2;
            seite = new Seite(this) { Dock = DockStyle.Right, Width = S(272), TabIndex = 1 };
            Controls.Add(links);
            Controls.Add(seite);

            Auffrischen();
            ActiveControl = regal;
            Activated += delegate { if (wartet) return; Auffrischen(); Suchen(false); };
            uhr.Tick += delegate { if (WindowState != FormWindowState.Minimized && CanFocus && !wartet) Suchen(true); };
            Disposed += delegate { uhr.Dispose(); };
            Shown += delegate { BilderHolen(); Suchen(false); uhr.Start(); BeginInvoke((Action)delegate { HinweisZeigen(); Hinzufuegen(dateien); }); };
        }

        void HinweisZeigen()
        {
            try { if (liste.HinweisGesehen) return; }
            catch (IOException) { return; }
            Infofenster.Hinweis(this);
            liste.HinweisMerken();
        }

        public LinkLabel Link(string text, Action tun)
        {
            var link = new LinkLabel
            {
                Text = text, AutoSize = true, LinkColor = Dunkel.Nebentext, ActiveLinkColor = Dunkel.Text, LinkBehavior = LinkBehavior.HoverUnderline,
                BackColor = Color.Transparent, Font = Schrift(13), Margin = Padding.Empty
            };
            link.LinkClicked += delegate { tun(); };
            return link;
        }

        public LinkLabel Unterstuetzte()
        {
            return Link(Sprache.T("Unterstützte Spiele", "Supported games"), delegate { ImBrowser(Rueckmeldung.Liste); });
        }

        public LinkLabel Lizenzen()
        {
            return Link(Sprache.T("Lizenzen", "Licenses"), delegate { ImBrowser(Rueckmeldung.Lizenzen); });
        }

        void Melde(string text)
        {
            meldung.Text = text;
            FussAnpassen();
        }

        void FussAnpassen()
        {
            bool leer = kacheln.Count == 0;
            unterstuetzte.Visible = lizenzen.Visible = leer;
            fuss.Visible = leer || meldung.Text != "";
            int breite = fuss.Parent.Width - fuss.Padding.Horizontal - (leer ? unterstuetzte.Width + unterstuetzte.Margin.Right + lizenzen.Width : 0) - S(8);
            if (breite <= 0) return;
            int hoehe = TextRenderer.MeasureText(meldung.Text == "" ? "x" : meldung.Text, meldung.Font, new Size(breite, int.MaxValue), TextFormatFlags.WordBreak | TextFormatFlags.NoPrefix).Height;
            fuss.Height = hoehe + S(4) + fuss.Padding.Vertical;
        }

        protected override bool ProcessDialogKey(Keys taste)
        {
            regal.Folgen = seite.Mitte.Folgen = true;
            try { return base.ProcessDialogKey(taste); }
            finally { regal.Folgen = seite.Mitte.Folgen = false; }
        }

        static List<string> Gezogen(IDataObject daten)
        {
            var gefunden = new List<string>();
            var dateien = daten.GetData(DataFormats.FileDrop) as string[];
            if (dateien != null) gefunden.AddRange(dateien);
            else
            {
                var text = daten.GetData(DataFormats.UnicodeText) as string;
                if (text != null && Steam.Nummer(text) != null) gefunden.Add(text.Trim());
            }
            return gefunden;
        }

        protected override void OnDragEnter(DragEventArgs e)
        {
            if (Gezogen(e.Data).Count > 0)
            {
                e.Effect = (e.AllowedEffect & DragDropEffects.Copy) != 0 ? DragDropEffects.Copy : DragDropEffects.Link;
                feld.Hell = true;
            }
            base.OnDragEnter(e);
        }

        protected override void OnDragLeave(EventArgs e)
        {
            feld.Hell = false;
            base.OnDragLeave(e);
        }

        protected override void OnDragDrop(DragEventArgs e)
        {
            feld.Hell = false;
            List<string> dateien = Gezogen(e.Data);
            BeginInvoke((Action)delegate { Hinzufuegen(dateien); });
            base.OnDragDrop(e);
        }

        void Aussuchen()
        {
            using (var dialog = new OpenFileDialog
            {
                Title = Sprache.T("Spiel aussuchen", "Choose a game"),
                Filter = Sprache.T("Spiele und Verknüpfungen|*.exe;*.lnk;*.url|Alle Dateien|*.*", "Games and shortcuts|*.exe;*.lnk;*.url|All files|*.*"),
                DereferenceLinks = false, Multiselect = true
            })
                if (dialog.ShowDialog(this) == DialogResult.OK) Hinzufuegen(new List<string>(dialog.FileNames));
        }

        void Hinzufuegen(List<string> dateien)
        {
            if (wartet) return;
            foreach (string datei in dateien)
            {
                Eintrag spiel;
                try
                {
                    spiel = Programm.EchtesZiel(datei);
                    spiel.Exe = Path.GetFullPath(spiel.Exe);
                }
                catch (NichtGefunden fehler) { Programm.Melden(this, fehler.Message); continue; }
                catch (Exception fehler) { Programm.Melden(this, Programm.Misslungen + fehler.Message); continue; }

                if (!Aufnehmen(spiel)) continue;
                regal.Folgen = true;
                regal.ScrollControlIntoView(kacheln.Find(k => k.Spiel.Exe == ausgewaehlt));
                regal.Folgen = false;
            }
        }

        bool Aufnehmen(Eintrag spiel)
        {
            Modus modus = Kern.ModusVon(Path.GetDirectoryName(spiel.Exe));
            if (modus == Modus.Keiner && File.Exists(spiel.Exe) && Erkennung.IstWindowsProgramm(spiel.Exe) && !Module.Erlaubt(spiel.Exe))
            {
                if (Meldungsfenster.WunschZeigen(this, Sprache.T("Dieses Spiel wird noch nicht unterstützt. Es wurde nichts verändert.", "This game isn't supported yet. Nothing was changed."))) ImBrowser(Rueckmeldung.Adresse(spiel.Exe, Meldeart.Wunsch));
                return false;
            }
            if (!Aendern(spiel.Exe, modus == Modus.Keiner ? Kern.AbWerk : modus)) return false;

            liste.Dazu(spiel);
            string nummer = EchoPatch.Nummer(spiel.Exe) ?? Steam.NummerZu(spiel.Exe);
            if (nummer != null) liste.Einblenden(nummer);
            ausgewaehlt = spiel.Exe;
            Auffrischen();
            RechteKlaeren(spiel.Exe);
            return true;
        }

        void Suchen(bool kurz)
        {
            if (sucht || !IsHandleCreated) return;
            sucht = true;
            ThreadPool.QueueUserWorkItem(delegate
            {
                List<Fund> neu = null;
                List<string> wo = steam;
                try
                {
                    if (!kurz) wo = Steamordner();
                    neu = Steam.Installiert(Module.Nummern, wo);
                    foreach (Fund fund in Heroic.Installiert(Module.Nummern, kurz)) if (!Dabei(neu, fund)) neu.Add(fund);
                    neu.AddRange(Gog.Installiert(Module.Nummern, kurz).FindAll(g => !neu.Exists(f => f.Quelle == "heroic" && f.Ordner.Equals(g.Ordner, StringComparison.OrdinalIgnoreCase))));
                }
                catch (Exception) { }
                try
                {
                    BeginInvoke((Action)delegate
                    {
                        sucht = false;
                        steam = wo;
                        if (neu == null) return;
                        bool weniger = gefunden.Exists(f => !Dabei(neu, f)), mehr = neu.Exists(f => !Dabei(gefunden, f));
                        if (weniger && !wenigerGesehen)
                        {
                            wenigerGesehen = true;
                            neu.AddRange(gefunden.FindAll(f => !Dabei(neu, f)));
                        }
                        else wenigerGesehen = false;
                        bool erstes = !nachgesehen;
                        nachgesehen = true;
                        if (!weniger && !mehr && !erstes) return;
                        gefunden = neu;
                        Auffrischen();
                    });
                }
                catch (InvalidOperationException) { }
            });
        }

        static bool Dabei(List<Fund> liste, Fund fund)
        {
            return liste.Exists(f => f.Nummer == fund.Nummer && f.Ordner.Equals(fund.Ordner, StringComparison.OrdinalIgnoreCase));
        }

        public void Einrichten(Fund fund)
        {
            try { if (Aufnehmen(new Eintrag { Exe = fund.Quelle != null ? Heroic.ExeZu(fund) : Path.GetFullPath(Steam.Exe("steam://rungameid/" + fund.Nummer, Steamordner())) })) liste.Einblenden(fund.Merkmal); }
            catch (NichtGefunden fehler) { Programm.Melden(this, fehler.Message); }
            catch (Exception fehler) { Programm.Melden(this, Programm.Misslungen + fehler.Message); }
        }

        public void Ausblenden(Fund fund)
        {
            liste.Ausblenden(fund.Merkmal);
            Auffrischen();
        }

        public void WiederZeigen()
        {
            liste.Einblenden(null);
            Auffrischen();
        }

        static bool Gehoert(string exe, Fund fund)
        {
            return exe.StartsWith(fund.Ordner + "\\", StringComparison.OrdinalIgnoreCase) && (EchoPatch.Nummer(exe) ?? fund.Nummer) == fund.Nummer;
        }

        void Unterscheiden(List<Kachel> alle)
        {
            var laeden = new List<string>();
            foreach (Kachel kachel in alle)
            {
                Kachel diese = kachel;
                bool doppelt = alle.Exists(k => k != diese && k.Titel.Equals(diese.Titel, StringComparison.OrdinalIgnoreCase));
                laeden.Add(doppelt ? Laden(diese) : null);
            }
            for (int i = 0; i < alle.Count; i++)
            {
                string laden = laeden[i], titel = alle[i].Titel;
                bool gleich = false;
                for (int j = 0; j < alle.Count; j++) gleich |= j != i && laeden[j] == laden && alle[j].Titel.Equals(titel, StringComparison.OrdinalIgnoreCase);
                bool doppelt = alle.FindAll(k => k.Titel.Equals(titel, StringComparison.OrdinalIgnoreCase)).Count > 1;
                if (doppelt && nachgesehen && (laden == null || gleich)) laden = Path.GetFileName(alle[i].Fund != null ? alle[i].Fund.Ordner : Path.GetDirectoryName(alle[i].Spiel.Exe));
                alle[i].Laden = laden;
            }
        }

        string Laden(Kachel kachel)
        {
            Fund fund = kachel.Fund ?? gefunden.Find(f => Gehoert(kachel.Spiel.Exe, f));
            if (fund != null) return fund.Laden;
            return kachel.Spiel.Exe.IndexOf(@"\steamapps\common\", StringComparison.OrdinalIgnoreCase) >= 0 ? "Steam" : null;
        }

        public void Waehlen(string exe)
        {
            if (exe == ausgewaehlt) return;
            ausgewaehlt = exe;
            Melde("");
            Auffrischen();
        }

        public Modus ModusVon(string exe)
        {
            try { return Kern.ModusVon(Path.GetDirectoryName(exe)); }
            catch (IOException) { return Modus.Keiner; }
            catch (UnauthorizedAccessException) { return Modus.Keiner; }
        }

        public void Umstellen(string exe, Modus modus)
        {
            Aendern(exe, modus);
            Auffrischen();
        }

        public void Umlegen(string exe, string schalter, bool an)
        {
            Modus modus = Kern.ModusVon(Path.GetDirectoryName(exe));
            if (modus != Modus.Keiner) Aendern(exe, modus, schalter, an);
            Auffrischen();
        }

        public void Starten(Eintrag spiel)
        {
            if (spiel.Exe == gestartet && (DateTime.UtcNow - gestartetUm).Duration() < TimeSpan.FromSeconds(3)) return;
            gestartet = spiel.Exe;
            gestartetUm = DateTime.UtcNow;
            Waehlen(spiel.Exe);

            string ordner = Path.GetDirectoryName(spiel.Exe);
            Modus modus = Kern.ModusVon(ordner);
            if (modus == Modus.Keiner)
            {
                Auffrischen();
                return;
            }
            if (Kern.Laeuft(ordner))
            {
                Melde(Spieleliste.Anzeigename(spiel.Exe) + Sprache.T(" läuft schon. Minimiert ist es unsichtbar, ein Klick in der Taskleiste holt es zurück. "
                        + "Ist es dort nicht, hängt es: im Task-Manager beenden.",
                    " is already running. It's invisible while minimized, a click in the taskbar brings it back. If it isn't there, it's stuck: close it in the Task Manager."));
                return;
            }

            string repariert = "";
            if (!kern.Vollstaendig(spiel.Exe))
            {
                if (!Aendern(spiel.Exe, modus)) return;
                if (modus != Modus.Ohne || EchoPatch.Neben(ordner)) repariert = Sprache.T(" Im Spielordner fehlten Dateien dieses Programms oder waren älter, sie sind jetzt erneuert.",
                    " Some of this program's files in the game folder were missing or older, they have been renewed.");
            }
            RechteKlaeren(spiel.Exe);
            try { Melde(Spielstart.Starten(spiel) + repariert); }
            catch (Win32Exception fehler) { Programm.Melden(this, Sprache.T("Das Spiel ließ sich nicht starten.\n\n", "The game couldn't be started.\n\n") + fehler.Message); }
        }

        public void Melden(string exe)
        {
            DialogResult antwort = Infofenster.LaeuftEs(this, Spieleliste.Anzeigename(exe));
            if (antwort == DialogResult.Yes) ImBrowser(Rueckmeldung.Adresse(exe, Meldeart.Laeuft));
            if (antwort == DialogResult.No) ImBrowser(Rueckmeldung.Adresse(exe, Meldeart.LaeuftNicht));
        }

        public void ImBrowser(string adresse)
        {
            try { using (Process.Start(adresse)) { } }
            catch (Win32Exception fehler) { Programm.Melden(this, Sprache.T("Der Browser ließ sich nicht öffnen.\n\n", "The browser couldn't be opened.\n\n") + fehler.Message); }
        }

        public void Entfernen(string exe)
        {
            if (!Directory.Exists(Path.GetPathRoot(exe)))
            {
                if (Programm.Meldung(this, string.Format(Sprache.T("Das Laufwerk {0} ist gerade nicht da. Das Programm kann dort nichts zurücksetzen.\n\nTrotzdem aus der Liste nehmen?",
                    "Drive {0} isn't available right now. The program can't reset anything there.\n\nRemove the game from the list anyway?"), Path.GetPathRoot(exe)), MessageBoxButtons.YesNo) != DialogResult.Yes) return;
                Melde(Sprache.T("Aus der Liste genommen. Auf dem Laufwerk wurde nichts verändert.", "Removed from the list. Nothing was changed on the drive."));
            }
            else
            {
                if (ModusVon(exe) == Modus.Ohne && Geschwister(exe).Exists(e => e.Exe != exe))
                    Melde(Sprache.T("Aus der Liste genommen. EchoPatch bleibt für die anderen Teile da.", "Removed from the list. EchoPatch stays for the other games."));
                else if (!Aendern(exe, Modus.Keiner)) return;
            }
            liste.Weg(exe);
            Auffrischen();
            RechteZurueck(exe);
        }

        bool Aendern(string exe, Modus modus, string schalter = null, bool an = false)
        {
            Cursor.Current = Cursors.WaitCursor;
            try
            {
                Ergebnis ergebnis = Programm.Aendern(kern, exe, modus, schalter, an);
                if (ergebnis.Ausgang == Ausgang.Abgelehnt)
                {
                    if (!ergebnis.Wuenschbar) Programm.Melden(this, ergebnis.Text);
                    else if (Meldungsfenster.WunschZeigen(this, ergebnis.Text)) ImBrowser(Rueckmeldung.Adresse(exe, Meldeart.Wunsch));
                    return false;
                }
                Melde(ergebnis.Text);
                return true;
            }
            catch (UnauthorizedAccessException fehler)
            {
                if (!Programm.IstAdministrator()) return AlsAdministrator(Programm.AlsAngabe(exe, modus, schalter, an), modus == Modus.Keiner ? Kern.Entfernt : "");
                Programm.Melden(this, Sprache.T("Das hat nicht geklappt, es wurde nichts verändert.\n\n", "That didn't work, nothing was changed.\n\n") + fehler.Message);
            }
            catch (Exception fehler)
            {
                Programm.Melden(this, Programm.Misslungen + fehler.Message);
            }
            finally { Cursor.Current = Cursors.Default; }
            return false;
        }

        public bool Laedt { get; private set; }

        public void PatchHolen(Eintrag spiel)
        {
            if (Laedt) return;
            string exe = spiel.Exe, ordner = Path.GetDirectoryName(exe), da = EchoPatch.Eingebaut(ordner), titel = EchoPatch.Titel(ordner);
            Laedt = true;
            Melde(Sprache.T("Sucht die neueste Fassung …", "Looking for the latest version …"));
            Auffrischen();
            Patchfassung laufend = null;
            var uhr = new System.Windows.Forms.Timer { Interval = 200 };
            uhr.Tick += delegate
            {
                Patchfassung was = laufend;
                if (IsDisposed || !Laedt) uhr.Dispose();
                else if (was != null) Melde(Ladestand(was));
            };
            uhr.Start();
            ThreadPool.QueueUserWorkItem(delegate
            {
                Patchfassung neu = null;
                byte[] zip = null;
                string fehler = null;
                try
                {
                    neu = EchoPatch.Neueste(ordner);
                    if (neu.Name != da)
                    {
                        EchoPatch.Geladen = 0;
                        laufend = neu;
                        zip = EchoPatch.Laden(neu);
                    }
                }
                catch (InvalidDataException e) { fehler = e.Message; }
                catch (Exception e)
                {
                    fehler = Sprache.T(titel + " ließ sich nicht laden. Es wurde nichts verändert.\n\n", titel + " couldn't be downloaded. Nothing was changed.\n\n") + e.Message;
                }
                try
                {
                    BeginInvoke((Action)delegate
                    {
                        Laedt = false;
                        uhr.Dispose();
                        Melde("");
                        if (fehler != null) Programm.Melden(this, fehler);
                        else if (zip == null) Melde(Sprache.T(EchoPatch.Genau(titel, da) + " ist schon die neueste Fassung.", EchoPatch.Genau(titel, da) + " is already the latest version."));
                        else if (PatchAendern(() => Kern.PatchEinbauen(ordner, zip, neu), Programm.PatchLaden, exe))
                        {
                            string jetzt = EchoPatch.Eingebaut(ordner);
                            if (EchoPatch.Neben(ordner) && Kern.ModusVon(ordner) == Modus.Ohne && !Aendern(exe, Modus.Ohne)) { Auffrischen(); return; }
                            if (da == null) Melde(EchoPatch.Installiert(ordner, jetzt));
                            else Melde(EchoPatch.Aktualisiert(ordner, da, jetzt));
                        }
                        Auffrischen();
                    });
                }
                catch (InvalidOperationException) { }
            });
        }

        static string Ladestand(Patchfassung was)
        {
            const double Mega = 1024 * 1024;
            long ganz = was.Groesse + (was.Dazu == null ? 0 : was.Dazu.Groesse);
            string form = ganz < 10 * Mega ? "0.0" : "0", da = (Math.Min(EchoPatch.Geladen, ganz) / Mega).ToString(form), alles = (ganz / Mega).ToString(form);
            return Sprache.T(was.Titel + " wird geladen … " + da + " von " + alles + " MB", "Downloading " + was.Titel + " … " + da + " of " + alles + " MB");
        }

        public void PatchEntfernen(string exe)
        {
            if (Laedt) return;
            List<Eintrag> teile = Geschwister(exe);
            string text = "", ordner = Path.GetDirectoryName(exe), zweiter = EchoPatch.Schalter(ordner);
            bool bleibt = EchoPatch.SchalterBleiben(ordner) && Kern.ModusVon(ordner) != Modus.Ohne;
            List<Modus> vorher = teile.ConvertAll(e => bleibt ? Kern.ModusVon(ordner) : EchoPatch.Vorher(e.Exe));
            List<bool> intro = teile.ConvertAll(e => bleibt ? Kern.An(ordner, Vorspann.Schalter) : EchoPatch.IntroVorher(e.Exe)), ui = teile.ConvertAll(e => bleibt ? Kern.An(ordner, zweiter) : EchoPatch.UiVorher(e.Exe));
            if (PatchAendern(delegate
            {
                Ergebnis ergebnis = EchoPatch.Entfernen(ordner);
                text = ergebnis.Text;
                return ergebnis;
            }, Programm.PatchWeg, exe))
            {
                bool alle = true;
                for (int i = 0; i < teile.Count; i++)
                {
                    if (!File.Exists(teile[i].Exe)) continue;
                    Modus modus = vorher[i] == Modus.Keiner ? Kern.AbWerk : vorher[i];
                    alle &= Aendern(teile[i].Exe, modus, intro[i] ? Vorspann.Schalter : null, intro[i]);
                    if (ui[i]) alle &= Aendern(teile[i].Exe, modus, zweiter, true);
                }
                if (alle) Melde(text);
            }
            Auffrischen();
        }

        List<Eintrag> Geschwister(string exe)
        {
            string haupt = EchoPatch.Haupt(Path.GetDirectoryName(exe));
            return haupt == null ? new List<Eintrag>() : liste.Lesen().FindAll(e => haupt.Equals(EchoPatch.Haupt(Path.GetDirectoryName(e.Exe)), StringComparison.OrdinalIgnoreCase));
        }

        bool PatchAendern(Func<Ergebnis> tun, string angabe, string exe)
        {
            try
            {
                Ergebnis ergebnis = tun();
                if (ergebnis.Ausgang == Ausgang.Abgelehnt) Programm.Melden(this, ergebnis.Text);
                else
                {
                    Melde(ergebnis.Text);
                    return true;
                }
            }
            catch (UnauthorizedAccessException fehler)
            {
                if (!Programm.IstAdministrator()) return AlsAdministrator(angabe + " \"" + exe + "\"", "");
                Programm.Melden(this, Programm.Misslungen + fehler.Message);
            }
            catch (Exception fehler) { Programm.Melden(this, Programm.Misslungen + fehler.Message); }
            return false;
        }

        void RechteKlaeren(string exe)
        {
            if (!Rechte.Da(exe) || liste.OhneAdministrator(exe) == false) return;
            string warum = Gog.Von(exe)
                ? Sprache.T("GOG hat eingestellt, dass Windows dieses Spiel als Administrator und im Modus für Windows XP startet. Deshalb fragt Windows jedes Mal nach.\n\n",
                    "GOG has set this game to run as administrator and in Windows XP mode. That's why Windows asks for permission every time.\n\n")
                : Sprache.T("Windows startet dieses Spiel als Administrator und fragt deshalb jedes Mal nach.\n\n",
                    "Windows runs this game as administrator, so it asks for permission every time.\n\n");
            string dazu = Rechte.Welche(exe, false).Count == 0 ? "" : Sprache.T(" Dafür fragt Windows jetzt einmal nach.", " Windows will ask once now.");
            DialogResult antwort = Programm.Meldung(this, warum + Sprache.T("Mit coolboot braucht das Spiel das nicht. Wenn dich die Nachfrage stört, kann coolboot es abstellen.",
                    "With coolboot the game doesn't need this. If the prompt bothers you, coolboot can turn it off.") + dazu
                + Sprache.T(" Beim Entfernen stellt coolboot es wieder zurück.\n\nAbstellen?", " coolboot turns it back on when you remove the game.\n\nTurn it off?"), MessageBoxButtons.YesNo);
            if (antwort == DialogResult.No) liste.AdministratorMerken(exe, false);
            if (antwort != DialogResult.Yes) return;
            string alle = RechteDazu(exe, false), eigene = RechteDazu(exe, true);
            if ((Rechte.Welche(exe, false).Count == 0 || RechteAendern(exe, null, false)) && (Rechte.Welche(exe, true).Count == 0 || RechteAendern(exe, null, true)))
                liste.AdministratorMerken(exe, true, alle + "|" + eigene);
        }

        string RechteDazu(string exe, bool nutzer)
        {
            string frueher = liste.AdministratorWoerter(exe, nutzer);
            List<string> woerter = string.IsNullOrEmpty(frueher) ? new List<string>() : new List<string>(frueher.Split(','));
            woerter.AddRange(Rechte.Welche(exe, nutzer).FindAll(w => !Rechte.Drin(woerter, w)));
            return string.Join(",", woerter.ToArray());
        }

        void RechteZurueck(string exe)
        {
            string alle = liste.AdministratorWoerter(exe), eigene = liste.AdministratorWoerter(exe, true);
            if (liste.OhneAdministrator(exe) != null) liste.AdministratorMerken(exe, null);
            if (alle == null || !File.Exists(exe)) return;
            if (Rechte.Fehlende(exe, eigene, true).Count > 0) RechteAendern(exe, eigene, true);
            if (Rechte.Fehlende(exe, alle, false).Count == 0) return;
            if (Gog.Von(exe)) Programm.Melden(this, Sprache.T("coolboot stellt jetzt wieder her, was GOG bei diesem Spiel in Windows eingestellt hat. Dafür fragt Windows einmal nach.",
                "coolboot now restores what GOG had set in Windows for this game. Windows will ask once for that."));
            else Programm.Melden(this, Sprache.T("coolboot stellt jetzt zurück, dass Windows dieses Spiel als Administrator startet. Dafür fragt Windows einmal nach.",
                "coolboot now sets this game back to run as administrator. Windows will ask once for that."));
            RechteAendern(exe, alle, false);
        }

        bool RechteAendern(string exe, string zurueck, bool nutzer)
        {
            if (!nutzer && !Rechte.Direkt && !Programm.IstAdministrator())
                return AlsAdministrator((zurueck == null ? Programm.RechteWeg : Programm.RechteZurueck) + " \"" + exe + "\"" + (zurueck == null ? "" : " \"" + zurueck + "\""), "",
                    Sprache.T("Ohne deine Zustimmung bleibt die Einstellung, wie sie ist.", "Without your permission the setting stays as it is."));
            try
            {
                if (zurueck == null) Rechte.Weg(exe, nutzer);
                else Rechte.Zurueck(exe, zurueck, nutzer);
                return true;
            }
            catch (Exception fehler) { Programm.Melden(this, Programm.Misslungen + fehler.Message); return false; }
        }
        bool wartet;

        class Taub : IMessageFilter
        {
            public bool PreFilterMessage(ref Message m)
            {
                return (m.Msg >= 0x100 && m.Msg <= 0x109) || (m.Msg >= 0x200 && m.Msg <= 0x20E) || (m.Msg >= 0xA0 && m.Msg <= 0xAD);
            }
        }

        protected override void OnFormClosing(FormClosingEventArgs e)
        {
            if (wartet && e.CloseReason == CloseReason.UserClosing) e.Cancel = true;
            base.OnFormClosing(e);
        }

        bool AlsAdministrator(string angabe, string text, string abgelehnt = null)
        {
            var taub = new Taub();
            Application.AddMessageFilter(taub);
            wartet = true;
            Win32Exception nein = null;
            try
            {
                using (Process helfer = Process.Start(new ProcessStartInfo(Application.ExecutablePath, angabe) { Verb = "runas", UseShellExecute = true }))
                {
                    while (!helfer.WaitForExit(50)) Application.DoEvents();
                    if (helfer.ExitCode != 0) return false;
                }
                Melde(text);
                return true;
            }
            catch (Win32Exception fehler) { nein = fehler; }
            finally
            {
                Application.RemoveMessageFilter(taub);
                wartet = false;
                Activate();
            }
            if (nein != null)
                Programm.Melden(this, abgelehnt ?? Sprache.T("Für diesen Ordner braucht Windows deine Zustimmung. Ohne sie wurde nichts verändert.",
                    "Windows needs your permission for this folder. Without it, nothing was changed."));
            return false;
        }

        void Auffrischen()
        {
            List<Eintrag> eintraege;
            List<string> ausgeblendet;
            try { eintraege = liste.Lesen(); ausgeblendet = liste.Ausgeblendet; }
            catch (IOException) { return; }

            var neu = new List<Kachel>();
            foreach (Eintrag eintrag in eintraege)
            {
                Kachel da = kacheln.Find(k => k.Fund == null && k.Spiel.AlsZeile() == eintrag.AlsZeile() && !neu.Contains(k));
                if (da == null)
                {
                    da = new Kachel(this, eintrag);
                    da.Uebernehmen(kacheln.Find(k => k.Fund != null && Gehoert(eintrag.Exe, k.Fund)));
                }
                neu.Add(da);
            }

            List<Fund> frei = gefunden.FindAll(f => !eintraege.Exists(e => Gehoert(e.Exe, f)));
            int versteckt = frei.RemoveAll(f => ausgeblendet.Contains(f.Merkmal));
            foreach (Fund fund in frei)
            {
                Kachel da = kacheln.Find(k => k.Fund != null && k.Spiel.Exe == Path.Combine(fund.Ordner, fund.Nummer));
                if (da == null)
                {
                    da = new Kachel(this, fund);
                    da.Uebernehmen(kacheln.Find(k => k.Fund == null && Gehoert(k.Spiel.Exe, fund)));
                }
                neu.Add(da);
            }
            neu.Sort((a, b) => Spieleliste.Vergleichen(a.Titel, a.Spiel.Exe, b.Titel, b.Spiel.Exe));
            Unterscheiden(neu);
            verstecktes.Text = string.Format(Sprache.T("Ausgeblendete zeigen ({0})", "Show hidden ({0})"), versteckt);
            verstecktes.Visible = versteckt > 0;
            kopf.Height = S(versteckt > 0 ? 40 : 16);

            int stelle = kacheln.FindIndex(k => k.Spiel.Exe == ausgewaehlt);
            bool anders = neu.Count != kacheln.Count || regal.Controls.Count == 0;
            for (int i = 0; i < neu.Count && !anders; i++) anders = neu[i] != kacheln[i];
            if (anders)
            {
                List<Kachel> alte = kacheln.FindAll(k => !neu.Contains(k));
                kacheln = neu;
                feld.Gross = neu.Count == 0;
                var reihe = new List<Control>(neu.ToArray());
                reihe.Add(feld);
                regal.Reihe = reihe;
                foreach (Kachel alt in alte) alt.Dispose();
            }

            if (neu.Count > 0 && !neu.Exists(k => k.Spiel.Exe == ausgewaehlt)) ausgewaehlt = neu[Math.Max(0, Math.Min(stelle, neu.Count - 1))].Spiel.Exe;
            foreach (Kachel kachel in neu)
            {
                kachel.Ausgewaehlt = kachel.Spiel.Exe == ausgewaehlt;
                kachel.Auffrischen();
                if (kachel.Spiel.Exe != ausgewaehlt) continue;
                if (kachel.Fund != null) seite.Zeigen(kachel.Fund, kachel.GanzerTitel);
                else seite.Zeigen(kachel.Spiel, kachel.GanzerTitel);
            }
            seite.Visible = neu.Count > 0;
            FussAnpassen();
            BilderHolen();
        }

        void BilderHolen()
        {
            if (!IsHandleCreated) return;
            List<Kachel> offen = kacheln.FindAll(k => !k.Gesucht);
            if (offen.Count == 0) return;
            int symbol = S(64);
            foreach (Kachel kachel in offen) kachel.Gesucht = true;
            ThreadPool.QueueUserWorkItem(delegate
            {
                List<string> steam = Steamordner();
                foreach (Kachel kachel in offen)
                {
                    Kachelbild bild = kachel.Fund != null ? Kachelbild.Laden(kachel.Fund, steam) : Kachelbild.Laden(kachel.Spiel.Exe, symbol, steam);
                    if (bild == null) continue;
                    Kachel wohin = kachel;
                    try { BeginInvoke((Action)delegate { if (wohin.IsDisposed) bild.Dispose(); else wohin.Bild = bild; }); }
                    catch (InvalidOperationException) { return; }
                }
            });
        }
    }
}
