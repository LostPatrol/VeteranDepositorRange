async function scenario(ctx) {
    const {pawn} = ctx.peer;
    const stats = get(pawn, 'PawnStatsComponent');
    const stat = load('/Game/GameElements/PawnStats/PST_ExpertDepositorDistance.PST_ExpertDepositorDistance', 'PawnStat');
    await wait(1600);
    assert(actors('BP_VdrSettings_C').length === 1, 'local settings without Hub');
    assert(!actors('BP_VdrHub_C').length, 'no registrar without Hub');
    assert(!actors('BP_DepositorRange_C').length, 'no perk');
    call(stats, 'AddModifier', stat, 10);
    await wait(1300);
    const ranges = actors('BP_DepositorRange_C');
    assert(ranges.length > 0, 'stock range', ranges.map(name));
    await windowEvent({op:'screen', name:'standalone'});
}
