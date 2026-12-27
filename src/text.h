// Every string the player sees, in Chinese and English.
#pragma once

enum Str {
    T_Title, T_Game, T_New, T_Replay, T_Stats, T_Exit, T_Level0, T_Level1, T_Level2, T_Custom, T_CustomDots,
    T_Options, T_Sound, T_Music, T_Animate, T_Question, T_Confirm, T_Night, T_Help, T_HowTo, T_About,
    T_Hint, T_Won, T_Best, T_Lost, T_Again, T_AskAbandon, T_AskAbandonFree, T_WonTime, T_WonBest, T_WonHint, T_Width, T_Height, T_Flowers, T_Ok, T_Cancel, T_Close,
    T_Reset, T_AskReset, T_StatsBody, T_StatsTimes, T_None, T_Seconds, T_HowToBody, T_AboutBody, T_Count
};

inline const wchar_t* tr(Str id, bool english) {
    static const wchar_t* const table[T_Count][2] = {
        {L"藏花园", L"Petal Patch"},
        {L"游戏(&G)", L"&Game"},
        {L"新游戏(&N)\tF2", L"&New game\tF2"},
        {L"重玩本局(&R)\tCtrl+R", L"&Replay this board\tCtrl+R"},
        {L"统计(&S)…\tF4", L"&Statistics…\tF4"},
        {L"退出(&X)", L"E&xit"},
        {L"花坛　9×9，10 朵花", L"Flower bed   9×9, 10 flowers"},
        {L"花园　16×16，40 朵花", L"Garden   16×16, 40 flowers"},
        {L"花海　30×16，99 朵花", L"Meadow   30×16, 99 flowers"},
        {L"自定义", L"Custom"},
        {L"自定义(&C)…", L"&Custom…"},
        {L"选项(&O)", L"&Options"},
        {L"音效(&S)", L"&Sound effects"},
        {L"背景音乐(&M)", L"Background &music"},
        {L"动画(&A)", L"&Animation"},
        {L"启用问号标记(&Q)", L"&Question marks"},
        {L"放弃对局前询问(&C)", L"As&k before abandoning a game"},
        {L"夜间外观(&N)", L"&Night look"},
        {L"帮助(&H)", L"&Help"},
        {L"玩法说明(&H)\tF1", L"&How to play\tF1"},
        {L"关于(&A)", L"&About"},
        {L"新游戏", L"New game"},
        {L"满园花开！%ls", L"In full bloom! %ls"},
        {L"新纪录！%ls", L"New record! %ls"},
        {L"哎呀，踩到花了", L"Oops, a flower"},
        {L"点这里再来一局", L"Click to play again"},
        {L"放弃当前这局吗？它会计为一次失败。", L"Abandon the current game? It will count as a loss."},
        {L"放弃当前这局吗？", L"Abandon the current game?"},
        {L"恭喜！用时 %ls", L"Congratulations! Time: %ls"},
        {L"恭喜，新纪录！用时 %ls", L"Congratulations, a new record! %ls"},
        {L"点一下继续赏花，按空格再来一局", L"Click to see the garden, Space to play again"},
        {L"宽度（8–40）", L"Width (8–40)"},
        {L"高度（8–24）", L"Height (8–24)"},
        {L"花朵数量（至少 5）", L"Flowers (at least 5)"},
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
        {L"绿叶下面藏着花。拨开所有没有花的格子，别踩到花，就赢了。\n\n"
         L"数字表示周围 8 格里有几朵花。第一次翻开的一定是一片空白。\n\n"
         L"左键　翻开格子\n右键　插上或拔掉风车，标出花的位置\n"
         L"双击数字、中键，或左右键同时按　风车数量与数字相符时，翻开其余相邻格子\n\n"
         L"键盘：方向键移动，空格翻开，F 插风车\n\n"
         L"没玩完就关闭也没关系，下次打开会接着玩。重玩的对局和自定义难度不计入统计。",
         L"Flowers are hiding under the leaves. Uncover every cell without a flower, and step on none, to win.\n\n"
         L"A number tells how many flowers are in the 8 cells around it. Your first cell always opens a blank area.\n\n"
         L"Left click: uncover a cell\nRight click: place or remove a pinwheel to mark a flower\n"
         L"Double-click a number, middle click, or left+right together: when the pinwheels match the number, "
         L"uncover the other cells around it\n\n"
         L"Keyboard: arrows move, Space uncovers, F places a pinwheel\n\n"
         L"You can close the game any time and continue later. Replayed and custom boards do not count in the statistics."},
        {L"藏花园 1.2.0\n\n一款原创的扫雷类益智游戏。\n画面、音效与音乐均由程序生成。",
         L"Petal Patch 1.2.0\n\nAn original mine-clearing puzzle game.\nAll art, sound and music is generated in code."},
    };
    return table[id][english];
}
