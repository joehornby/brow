static NSString *viewportHint(void) {
    return separatePages() ? @"Type in the bar under a view to change its page."
                           : @"Each view keeps its layout size. All views show at the same scale.";
}
static NSString *presetName(NSSize size) {
    for (NSArray *preset in viewportPresets())
        if (([preset[1] doubleValue] == size.width && [preset[2] doubleValue] == size.height) ||
            ([preset[1] doubleValue] == size.height && [preset[2] doubleValue] == size.width)) return preset[0];
    return @"Custom";
}
- (void)showViewports:(NSButton *)button {
    if (![self prepareToolFrom:button]) return;
    NSView *body = [NSView new];
    body.identifier = @"views";
    [self drawViews:body];
    [self showToolView:body from:button];
}
- (void)drawViews:(NSView *)body {
    NSArray<NSView *> *old = body.subviews.copy;
    [old makeObjectsPerformSelector:@selector(removeFromSuperview)];
    dispatch_async(dispatch_get_main_queue(), ^{ (void)old; });
    NSArray<Viewport *> *views = self.viewports ?: @[];
    NSUInteger count = views.count;
    CGFloat height = 270 + MAX(count, 1) * 30;
    [body setFrameSize:NSMakeSize(340, height)];
    caption(body, @"Views", NSMakeRect(18, height - 39, 304, 21), YES);
    if (!count)
        caption(body, @"No views. The page fills the window.", NSMakeRect(18, height - 70, 304, 19), NO).textColor =
            NSColor.secondaryLabelColor;
    NSMutableArray<NSView *> *order = [NSMutableArray array];
    for (NSUInteger i = 0; i < count; i++) {
        CGFloat y = height - 72 - i * 30;
        NSTextField *name = caption(body, views[i].name, NSMakeRect(18, y + 2, 92, 19), NO);
        name.identifier = @"views.name";
        name.tag = i;
        name.lineBreakMode = NSLineBreakByTruncatingTail;
        for (NSUInteger side = 0; side < 2; side++) {
            NSTextField *field = [[NSTextField alloc] initWithFrame:NSMakeRect(114 + side * 80, y, 60, 22)];
            field.identifier = side ? @"views.height" : @"views.width";
            field.tag = i;
            field.integerValue = lround(side ? views[i].size.height : views[i].size.width);
            field.accessibilityLabel = [NSString stringWithFormat:@"View %lu %@", i + 1, side ? @"height" : @"width"];
            field.delegate = self;
            [body addSubview:field];
            [order addObject:field];
        }
        caption(body, @"×", NSMakeRect(178, y + 2, 14, 19), NO).textColor = NSColor.secondaryLabelColor;
        NSButton *turn = [NSButton buttonWithImage:[NSImage imageWithSystemSymbolName:@"rectangle.portrait.rotate" accessibilityDescription:nil]
                                            target:self action:@selector(rotateView:)];
        turn.bordered = NO;
        turn.frame = NSMakeRect(262, y, 28, 22);
        turn.tag = i;
        turn.toolTip = @"Change between portrait and landscape";
        turn.accessibilityLabel = [NSString stringWithFormat:@"Rotate view %lu", i + 1];
        [body addSubview:turn];
        [order addObject:turn];
        NSButton *remove = [NSButton buttonWithImage:[NSImage imageWithSystemSymbolName:@"minus.circle" accessibilityDescription:nil]
                                              target:self action:@selector(removeView:)];
        remove.bordered = NO;
        remove.frame = NSMakeRect(294, y, 28, 22);
        remove.tag = i;
        remove.accessibilityLabel = [NSString stringWithFormat:@"Remove view %lu", i + 1];
        [body addSubview:remove];
        [order addObject:remove];
    }
    NSPopUpButton *add = [[NSPopUpButton alloc] initWithFrame:NSMakeRect(15, 188, 160, 28) pullsDown:YES];
    [add addItemWithTitle:@"Add View"];
    add.lastItem.tag = -2;
    NSArray<NSArray *> *presets = viewportPresets();
    for (NSUInteger i = 0; i < presets.count; i++) {
        [add addItemWithTitle:[NSString stringWithFormat:@"%@ · %@ × %@", presets[i][0], presets[i][1], presets[i][2]]];
        add.lastItem.tag = i;
    }
    [add.menu addItem:NSMenuItem.separatorItem];
    [add addItemWithTitle:@"Custom Size…"];
    add.lastItem.tag = -1;
    add.target = self;
    add.action = @selector(addView:);
    add.enabled = count < viewLimit;
    add.accessibilityLabel = @"Add view";
    [body addSubview:add];
    NSBox *line = [[NSBox alloc] initWithFrame:NSMakeRect(18, 176, 304, 1)];
    line.boxType = NSBoxSeparator;
    [body addSubview:line];
    NSButton *snap = [NSButton checkboxWithTitle:@"Snap to grid" target:self action:@selector(toggleSnap:)];
    snap.frame = NSMakeRect(18, 142, 180, 22);
    snap.state = [NSUserDefaults.standardUserDefaults boolForKey:@"snapViews"];
    [body addSubview:snap];
    NSButton *tidy = [NSButton buttonWithTitle:@"Tidy" target:self action:@selector(tidy:)];
    tidy.frame = NSMakeRect(236, 138, 90, 30);
    tidy.accessibilityLabel = @"Tidy views";
    [body addSubview:tidy];
    SizeSlider *margin = [[SizeSlider alloc] initWithFrame:NSMakeRect(18, 92, 304, 36) title:@"Margin"];
    margin.maximum = 200;
    margin.value = canvasMargin();
    margin.changed = ^(double value) { [app applyMargin:lround(value)]; };
    [body addSubview:margin];
    for (NSControl *control in @[snap, tidy]) control.enabled = count > 1;
    margin.enabled = count > 1;
    line = [[NSBox alloc] initWithFrame:NSMakeRect(18, 88, 304, 1)];
    line.boxType = NSBoxSeparator;
    [body addSubview:line];
    NSButton *sync = [NSButton checkboxWithTitle:@"Same page in all views" target:self
                                          action:@selector(toggleViewportSync:)];
    sync.frame = NSMakeRect(18, 54, 304, 22);
    sync.state = !separatePages();
    [body addSubview:sync];
    NSTextField *hint = caption(body, viewportHint(), NSMakeRect(18, 14, 304, 32), NO);
    hint.identifier = @"viewportHint";
    hint.textColor = NSColor.secondaryLabelColor;
    hint.font = [NSFont systemFontOfSize:12];
    hint.maximumNumberOfLines = 2;
    [order addObjectsFromArray:@[add, snap, tidy, sync]];
    for (NSUInteger i = 0; i < order.count; i++) order[i].nextKeyView = order[(i + 1) % order.count];
    if (self.toolPopover.contentViewController.view == body) self.toolPopover.contentSize = body.frame.size;
}
- (NSView *)viewsBody {
    NSView *body = self.toolPopover.shown ? self.toolPopover.contentViewController.view : nil;
    return [body.identifier isEqual:@"views"] ? body : nil;
}
- (void)addView:(NSPopUpButton *)sender {
    NSInteger tag = sender.selectedItem.tag;
    NSArray<NSArray *> *presets = viewportPresets();
    if (tag < -1 || tag >= (NSInteger)presets.count || self.viewports.count >= viewLimit) return;
    Viewport *view = tag < 0 ? [Viewport named:@"Custom" size:NSMakeSize(800, 600)]
        : [Viewport named:presets[tag][0] size:NSMakeSize([presets[tag][1] doubleValue], [presets[tag][2] doubleValue])];
    self.viewports = [(self.viewports ?: @[]) arrayByAddingObject:view];
    unlockViews();
    [self syncViewports];
    NSView *body = [self viewsBody];
    if (!body) return;
    [self drawViews:body];
    for (NSTextField *field in body.subviews)
        if (tag < 0 && [field.identifier isEqual:@"views.width"] && field.tag + 1 == (NSInteger)self.viewports.count) [field selectText:nil];
}
- (void)removeView:(NSButton *)sender {
    NSMutableArray<Viewport *> *views = [NSMutableArray arrayWithArray:self.viewports ?: @[]];
    if (sender.tag < 0 || sender.tag >= (NSInteger)views.count) return;
    [views removeObjectAtIndex:sender.tag];
    self.viewports = views;
    unlockViews();
    [self syncViewports];
    NSView *body = [self viewsBody];
    if (body) [self drawViews:body];
}
- (BOOL)editViewField:(NSTextField *)field done:(BOOL)done {
    if (![field.identifier hasPrefix:@"views."]) return NO;
    BOOL high = [field.identifier isEqual:@"views.height"];
    Viewport *view = field.tag >= (NSInteger)self.viewports.count ? nil : self.viewports[field.tag];
    if (!view) return YES;
    NSInteger now = lround(high ? view.size.height : view.size.width);
    if (done) {
        field.integerValue = now;
        return YES;
    }
    NSString *text = field.currentEditor ? field.currentEditor.string : field.stringValue;
    NSScanner *scanner = [NSScanner scannerWithString:text];
    NSInteger typed = 0, low = 200, top = 4000;
    if (![scanner scanInteger:&typed] || !scanner.isAtEnd || typed < low) return YES;
    if (typed > top) {
        typed = top;
        if (field.currentEditor) field.currentEditor.string = @(top).stringValue;
        else field.integerValue = top;
    }
    if (typed == now) return YES;
    NSSize size = view.size;
    if (high) size.height = typed;
    else size.width = typed;
    view.size = size;
    view.name = presetName(size);
    for (NSTextField *name in field.superview.subviews)
        if ([name.identifier isEqual:@"views.name"] && name.tag == field.tag) name.stringValue = view.name;
    unlockViews();
    [self syncViewports];
    return YES;
}
- (void)rotateView:(NSButton *)sender {
    if (sender.tag >= 0 && sender.tag < (NSInteger)self.viewports.count) [self rotate:self.viewports[sender.tag]];
}
- (void)rotate:(Viewport *)view {
    NSSize size = view.size;
    if (self.manualLayout)
        view.at = NSMakePoint(round(view.at.x + (size.width - size.height) * self.viewScale / 2),
                              round(view.at.y + (size.height - size.width) * self.viewScale / 2));
    view.size = NSMakeSize(size.height, size.width);
    unlockViews();
    [self syncViewports];
    NSView *body = [self viewsBody];
    if (body) [self drawViews:body];
}
- (void)applyMargin:(NSInteger)margin {
    holdLayout();
    [NSUserDefaults.standardUserDefaults setInteger:margin forKey:@"canvasMargin"];
    [self syncViewports];
}
- (void)toggleSnap:(NSButton *)sender {
    [NSUserDefaults.standardUserDefaults setBool:sender.state forKey:@"snapViews"];
    Surface *surface = surfaceOf(page());
    if (!sender.state || !self.manualLayout || !self.canvas) return;
    NSRect canvas = canvasRect(surface.bounds);
    self.base = nil;
    for (Viewport *view in self.viewports) {
        NSSize size = blockSize(view);
        view.at = NSMakePoint(snapped(view.at.x, NSWidth(canvas) - size.width, YES),
                              snapped(view.at.y, NSHeight(canvas) - size.height, YES));
    }
    [surface settle:^{ [surface arrange]; }];
}
- (void)toggleViewportSync:(NSButton *)sender {
    [NSUserDefaults.standardUserDefaults setBool:!sender.state forKey:@"isolateViewports"];
    for (NSTextField *hint in sender.superview.subviews)
        if ([hint.identifier isEqual:@"viewportHint"]) hint.stringValue = viewportHint();
    [self syncViewports];
}
- (void)followNavigation {
    Surface *surface = surfaceOf(page());
    NSArray<Tile *> *tiles = surface.subviews;
    Tile *leader = nil, *first = tiles.firstObject;
    for (Tile *tile in tiles)
        if ([tile led] && !leader) leader = tile;
    if ([NSUserDefaults.standardUserDefaults boolForKey:@"isolateViewports"]) return;
    if (leader && tiles.count > 1) visit(surface, leader.address, !surface.touched);
    for (Tile *tile in tiles)
        if (leader && tile != leader && ![tile.page.address isEqual:leader.address]) [tile follow:leader.address];
    NSString *now = first.page.address;
    BOOL arrived = !leader && !first.pending && !first.page.loading && !empty(now) && ![now isEqual:first.origin];
    if (arrived && tiles.count > 1 && surface.trail.count) surface.trail[surface.step] = now;
}
- (void)syncViewports {
    Surface *surface = surfaceOf(page());
    if (!surface || self.quitting) return;
    BOOL useChromium = chromium();
    NSArray<Viewport *> *wanted = self.viewports ?: @[];
    NSArray<Tile *> *tiles = surface.subviews.copy;
    Tile *kept = nil;
    for (Tile *tile in tiles)
        if (!kept && [wanted indexOfObjectIdenticalTo:tile.record] != NSNotFound) kept = tile;
    if (!kept) {
        kept = tiles.firstObject;
        kept.record = wanted.firstObject;
    }
    for (Tile *tile in tiles)
        if (tile != kept && [wanted indexOfObjectIdenticalTo:tile.record] == NSNotFound) [surface drop:tile];
    NSView<BrowPage> *active = page();
    BOOL activeKept = active.superview.superview == surface;
    NSString *address = (activeKept ? active : kept.page).address;
    for (Viewport *view in wanted) {
        if ([[surface.subviews valueForKey:@"record"] indexOfObjectIdenticalTo:view] != NSNotFound) continue;
        NSView<BrowPage> *extra = createPage(useChromium);
        if (!extra) break;
        [surface add:extra];
        Tile *tile = surface.subviews.lastObject;
        tile.record = view;
        if (address.length) [tile follow:address];
    }
    if (tiles.count == 1 && surface.subviews.count > 1) {
        retrace(surface, kept.page);
        NSString *heading = empty(kept.pending) ? kept.page.address : kept.pending;
        if (!empty(heading)) visit(surface, heading, NO);
    }
    [surface sortSubviewsUsingFunction:recordOrder context:(__bridge void *)wanted];
    BOOL separate = separatePages() && surface.subviews.count > 1;
    for (Tile *tile in surface.subviews)
        if ([tile.page isKindOfClass:WebPage.class]) ((WebPage *)tile.page).allowsBackForwardNavigationGestures = !linked(surface);
    if (surface.apart && !separate) {
        Tile *lead = activeKept && !blank((Tile *)active.superview) ? (Tile *)active.superview : nil;
        for (Tile *tile in surface.subviews)
            if (!lead && !blank(tile)) lead = tile;
        NSString *shared = empty(lead.pending) ? lead.page.address : lead.pending;
        if (linked(surface)) visit(surface, shared, NO);
        for (Tile *tile in surface.subviews) {
            BOOL there = [tile.page.address isEqual:shared] && !tile.pending && !tile.page.loading;
            if (lead && tile != lead && !there) [tile follow:shared];
        }
    }
    surface.apart = separate;
    surface.bars = separate && ![NSUserDefaults.standardUserDefaults boolForKey:@"toolbarHidden"];
    Tile *selected = separate && activeKept ? (Tile *)active.superview : surface.subviews.firstObject;
    self.pages[@(brow_current())] = selected.page;
    [surface select:separate ? selected : nil];
    [self fitCanvas];
    [self updateWindowCorners];
    if (self.focusMode) [self layoutFocus];
    [surface arrange];
    saveViews();
    [self syncPillNavigation:nil];
}
- (void)editViewportAddress:(Tile *)tile {
    [self dismiss];
    if (!self.barEditor) {
        NSTextField *editor = self.barEditor = [NSTextField new];
        editor.placeholderString = @"Search or enter URL";
        editor.accessibilityLabel = @"View address";
        editor.bezelStyle = NSTextFieldRoundedBezel;
        editor.font = [NSFont systemFontOfSize:12];
        editor.usesSingleLineMode = YES;
        editor.maximumNumberOfLines = 1;
        editor.lineBreakMode = NSLineBreakByClipping;
        editor.cell.wraps = NO;
        editor.cell.scrollable = YES;
        editor.delegate = self;
    }
    self.editedTile = tile;
    NSRect rect = [tile.superview convertRect:NSRectFromCGRect(tile.bar.frame) toView:self.window.contentView];
    self.barEditor.frame = NSInsetRect(rect, 0, -1);
    [self.window.contentView addSubview:self.barEditor positioned:NSWindowAbove relativeTo:nil];
    self.barEditor.stringValue = tile.page.address.length ? tile.page.address : tile.pending ?: @"";
    [self.window makeKeyAndOrderFront:nil];
    [self.barEditor selectText:nil];
    NSText *field = self.barEditor.currentEditor;
    [field scrollRangeToVisible:NSMakeRange(field.string.length, 0)];
}
- (void)endViewportEditing {
    self.editedTile = nil;
    [self.barEditor removeFromSuperview];
}
