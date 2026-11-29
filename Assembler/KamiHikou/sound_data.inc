; sound_data.inc: make_data.py が作る（手で直さない）。曲と、なめらかに高さが変わる音

m_open:
        DW    1451,31           ; C4
        DW    0,1
        DW    963,47           ; G4
        DW    0,1
        DW    717,125           ; C5
        DW    0,3
        DW    637,70           ; D5
        DW    0,1
        DW    565,235           ; E5
        DW    0,4
        DW    0,9
        DW    637,70           ; D5
        DW    0,1
        DW    717,62           ; C5
        DW    0,1
        DW    856,52           ; A4
        DW    0,1
        DW    963,93           ; G4
        DW    0,3
        DW    1148,39           ; E4
        DW    0,1
        DW    963,47           ; G4
        DW    0,1
        DW    856,52           ; A4
        DW    0,1
        DW    717,249           ; C5
        DW    0,5
        DW    $FFFF
m_clear:
        DW    1451,24           ; C4
        DW    0,1
        DW    1291,27           ; D4
        DW    0,1
        DW    1148,31           ; E4
        DW    0,1
        DW    963,37           ; G4
        DW    0,1
        DW    856,41           ; A4
        DW    0,1
        DW    717,98           ; C5
        DW    0,2
        DW    856,41           ; A4
        DW    0,1
        DW    717,49           ; C5
        DW    0,1
        DW    565,308           ; E5
        DW    0,5
        DW    $FFFF
m_over:
        DW    1148,112           ; E4
        DW    0,4
        DW    1291,50           ; D4
        DW    0,2
        DW    1451,89           ; C4
        DW    0,4
        DW    1728,37           ; A3
        DW    0,2
        DW    1942,67           ; G3
        DW    0,4
        DW    1728,224           ; A3
        DW    0,11
        DW    $FFFF
m_level:
        DW    1148,106           ; E4
        DW    0,4
        DW    963,127           ; G4
        DW    0,4
        DW    856,284           ; A4
        DW    0,7
        DW    963,127           ; G4
        DW    0,4
        DW    1148,106           ; E4
        DW    0,4
        DW    1291,190           ; D4
        DW    0,7
        DW    1451,85           ; C4
        DW    0,4
        DW    1291,95           ; D4
        DW    0,4
        DW    1148,106           ; E4
        DW    0,4
        DW    963,127           ; G4
        DW    0,4
        DW    1291,285           ; D4
        DW    0,11
        DW    0,24
        DW    1148,106           ; E4
        DW    0,4
        DW    963,127           ; G4
        DW    0,4
        DW    856,284           ; A4
        DW    0,7
        DW    717,169           ; C5
        DW    0,4
        DW    856,142           ; A4
        DW    0,4
        DW    963,253           ; G4
        DW    0,7
        DW    1148,106           ; E4
        DW    0,4
        DW    1291,95           ; D4
        DW    0,4
        DW    1451,85           ; C4
        DW    0,4
        DW    1291,95           ; D4
        DW    0,4
        DW    1451,254           ; C4
        DW    0,11
        DW    0,48
        DW    $FFFF
m_end:
        DW    1451,29           ; C4
        DW    0,1
        DW    1148,36           ; E4
        DW    0,1
        DW    963,43           ; G4
        DW    0,1
        DW    717,116           ; C5
        DW    0,2
        DW    637,65           ; D5
        DW    0,1
        DW    565,146           ; E5
        DW    0,2
        DW    637,65           ; D5
        DW    0,1
        DW    717,58           ; C5
        DW    0,1
        DW    856,49           ; A4
        DW    0,1
        DW    963,87           ; G4
        DW    0,2
        DW    856,49           ; A4
        DW    0,1
        DW    717,58           ; C5
        DW    0,1
        DW    637,65           ; D5
        DW    0,1
        DW    565,437           ; E5
        DW    0,7
        DW    $FFFF
; glide: DW 始めの半周期、終わりの半周期、1 周期ごとの変わり方（半周期の差。+ で低く、- で高く）
g_hit: DW 2383,5469,343    ; 160 Hz → 70 Hz、約 90 ミリ秒
g_wa: DW 736,708,65534    ; 510 Hz → 530 Hz、約 30 ミリ秒
g_wb: DW 548,532,65535    ; 680 Hz → 700 Hz、約 30 ミリ秒
g_sel: DW 856,943,6    ; 440 Hz → 400 Hz、約 35 ミリ秒
wilt_tab: DW 800,943,5    ; 470 Hz → 400 Hz、約 70 ミリ秒
        DW 876,1080,8    ; 430 Hz → 350 Hz、約 70 ミリ秒
        DW 994,1263,10    ; 380 Hz → 300 Hz、約 80 ミリ秒
        DW 1147,1519,16    ; 330 Hz → 250 Hz、約 80 ミリ秒
        DW 1354,1903,26    ; 280 Hz → 200 Hz、約 90 ミリ秒
        DW 1653,3183,48    ; 230 Hz → 120 Hz、約 200 ミリ秒
