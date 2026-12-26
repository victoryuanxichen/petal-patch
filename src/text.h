// Every string the player sees, in Chinese and English.
#pragma once

enum Str {
    T_Title, T_Game, T_New, T_Replay, T_Stats, T_Exit, T_Level0, T_Level1, T_Level2, T_Custom, T_CustomDots,
    T_Options, T_Sound, T_Animate, T_Question, T_Confirm, T_Night, T_Help, T_HowTo, T_About,
    T_Hint, T_Won, T_Best, T_Lost, T_Again, T_AskAbandon, T_Width, T_Height, T_Urchins, T_Ok, T_Cancel, T_Close,
    T_Reset, T_AskReset, T_StatsBody, T_StatsTimes, T_None, T_Seconds, T_HowToBody, T_AboutBody, T_Count
};

inline const wchar_t* tr(Str id, bool english) {
    static const wchar_t* const table[T_Count][2] = {
        {L"海胆滩", L"Urchin Shoal"},
        {L"游戏(&G)", L"&Game"},
        {L"新游戏(&N)\tF2", L"&New game\tF2"},
        {L"重玩本局(&R)\tCtrl+R", L"&Replay this board\tCtrl+R"},
        {L"统计(&S)…\tF4", L"&Statistics…\tF4"},
        {L"退出(&X)", L"E&xit"},
        {L"浅滩　10×10，12 只海胆", L"Shallows   10×10, 12 urchins"},
        {L"礁湾　18×14，40 只海胆", L"Reef   18×14, 40 urchins"},
        {L"深海　28×16，88 只海胆", L"Deep   28×16, 88 urchins"},
        {L"自定义", L"Custom"},
        {L"自定义(&C)…", L"&Custom…"},
        {L"选项(&O)", L"&Options"},
        {L"声音(&S)", L"&Sound"},
        {L"动画(&A)", L"&Animation"},
        {L"启用问号标记(&Q)", L"&Question marks"},
        {L"放弃对局前询问(&C)", L"As&k before abandoning a game"},
        {L"夜间外观(&N)", L"&Night look"},
        {L"帮助(&H)", L"&Help"},
        {L"玩法说明(&H)\tF1", L"&How to play\tF1"},
        {L"关于(&A)", L"&About"},
        {L"新游戏", L"New game"},
        {L"全部找到！%ls", L"All found! %ls"},
        {L"新纪录！%ls", L"New record! %ls"},
        {L"哎哟，踩到海胆了", L"Ouch, an urchin"},
        {L"点这里再来一局", L"Click to play again"},
        {L"放弃当前这局吗？它会计为一次失败。", L"Abandon the current game? It will count as a loss."},
        {L"宽度（8–40）", L"Width (8–40)"},
        {L"高度（8–24）", L"Height (8–24)"},
        {L"海胆数量（至少 5）", L"Urchins (at least 5)"},
        {L"确定", L"OK"},
        {L"取消", L"Cancel"},
        {L"关闭", L"Close"},
        {L"清空(&R)", L"&Reset"},
        {L"清空这个难度的统计吗？此操作无法撤销。", L"Reset the statistics for this level? This cannot be undone."},
        {L"已玩：%d\n获胜：%d\n胜率：%d%%\n当前：%ls\n最长连胜：%d\n最长连败：%d",
         L"Played: %d\nWon: %d\nWin rate: %d%%\nNow: %ls\nLongest winning run: %d\nLongest losing run: %d"},
        {L"最快用时", L"Fastest times"},
        {L"暂无", L"None yet"},
        {L"%d.%d 秒", L"%d.%d s"},
        {L"退潮后的沙滩上藏着海胆。翻开所有没有海胆的格子就赢了。\n\n"
         L"数字表示周围 8 格里有几只海胆。第一次翻开永远安全。\n\n"
         L"左键　翻开格子\n右键　放置或取下浮标，标出海胆\n"
         L"双击数字、中键，或左右键同时按　浮标数量与数字相符时，翻开其余相邻格子\n\n"
         L"键盘：方向键移动，空格翻开，F 放浮标\n\n"
         L"没玩完就关闭也没关系，下次打开会接着玩。重玩的对局和自定义难度不计入统计。",
         L"The tide is out and urchins are hiding in the sand. Uncover every cell without an urchin to win.\n\n"
         L"A number tells how many urchins are in the 8 cells around it. Your first cell is always safe.\n\n"
         L"Left click: uncover a cell\nRight click: place or remove a buoy to mark an urchin\n"
         L"Double-click a number, middle click, or left+right together: when the buoys match the number, "
         L"uncover the other cells around it\n\n"
         L"Keyboard: arrows move, Space uncovers, F places a buoy\n\n"
         L"You can close the game any time and continue later. Replayed and custom boards do not count in the statistics."},
        {L"海胆滩 1.0.0\n\n一款原创的扫雷类益智游戏。\n画面与声音均由程序生成。",
         L"Urchin Shoal 1.0.0\n\nAn original mine-clearing puzzle game.\nAll art and sound is generated in code."},
    };
    return table[id][english];
}
