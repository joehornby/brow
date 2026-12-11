static void check(BOOL ok, const char *message) {
    if (!ok) { fprintf(stderr,"FAIL: %s\n",message); exit(2); }
}
static void shortcut(NSString *key) {
    NSEvent *event=[NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint
        modifierFlags:NSEventModifierFlagCommand timestamp:NSProcessInfo.processInfo.systemUptime
        windowNumber:app.window.windowNumber context:nil characters:key charactersIgnoringModifiers:key
        isARepeat:NO keyCode:0];
    [NSApp sendEvent:event];
}
static void checkTopGesture(NSEventType followUp, BOOL shouldDrag) {
    NSPoint point = NSMakePoint(NSMidX(app.deck.bounds), NSMaxY(app.deck.bounds) - 16);
    NSPoint location = [app.deck convertPoint:point toView:nil];
    NSEvent *(^mouse)(NSEventType) = ^NSEvent *(NSEventType type) {
        return [NSEvent mouseEventWithType:type location:location modifierFlags:0 timestamp:0
            windowNumber:app.window.windowNumber context:nil eventNumber:1 clickCount:1 pressure:1];
    };
    [NSApp postEvent:mouse(followUp) atStart:YES];
    check(shouldStartWindowDrag(mouse(NSEventTypeLeftMouseDown)) == shouldDrag, "top strip distinguishes clicks and drags");
    NSEvent *queued = [NSApp nextEventMatchingMask:NSEventMaskFromType(followUp) untilDate:NSDate.distantPast
                                             inMode:NSEventTrackingRunLoopMode dequeue:YES];
    check(queued.type == followUp, "top strip leaves follow-up event available");
}
static void verifySwitches(void);
static NSButton *prefsButton(NSView *view, SEL action, NSInteger tag) {
    if ([view isKindOfClass:NSButton.class] && [(NSButton *)view action]==action && (tag == NSNotFound || view.tag==tag))
        return (NSButton *)view;
    for (NSView *child in view.subviews) {
        NSButton *button=prefsButton(child,action,tag);
        if (button) return button;
    }
    return nil;
}
static NSView *findView(NSView *view, NSString *identifier, NSInteger tag) {
    if ([view.identifier isEqual:identifier] && (![view isKindOfClass:NSControl.class] || ((NSControl *)view).tag==tag)) return view;
    for (NSView *child in view.subviews) {
        NSView *found=findView(child,identifier,tag);
        if (found) return found;
    }
    return nil;
}
static void focusSettingsTest(BOOL useChromium) {
    if (useChromium) check(brow_new(true,true),"Chromium focus test");
    [page() navigate:@"data:text/html,<title>Colour</title><body%20style='background:teal'>"];
    [app settings:nil];
    app.section=@"Window"; [app drawPreferences];
    for (NSUInteger i=0;i<4;i++) {
        if (!i) [app.geometryFields[i] selectText:nil];
        NSTextView *editor=(NSTextView *)app.preferences.firstResponder;
        check(editor && editor==app.geometryFields[i].currentEditor,"tab reaches next geometry field");
        [editor insertText:@[@"640",@"440",@"10",@"30"][i] replacementRange:NSMakeRange(0,editor.string.length)];
        if (i<3) [editor doCommandBySelector:@selector(insertTab:)];
    }
    [(NSTextView *)app.preferences.firstResponder doCommandBySelector:@selector(insertBacktab:)];
    check(app.preferences.firstResponder==app.geometryFields[2].currentEditor,"shift-tab reaches previous field");
    check(NSEqualSizes(app.window.frame.size,NSMakeSize(640,440)),"dimensions update during editing");
    check(NSMinX(app.window.frame)==NSMinX(app.window.screen.visibleFrame)+10,"position updates during editing");
    [prefsButton(app.preferences.contentView,@selector(applyGeometry:),1) performClick:nil];
    NSRect original=app.window.frame;
    check(NSEqualSizes(original.size,NSMakeSize(640,440)),"exact frame dimensions");
    check(fabs(NSMidX(original)-NSMidX(app.window.screen.visibleFrame))<=1,"window centered");
    [NSUserDefaults.standardUserDefaults setBool:NO forKey:@"solidBackdrop"];
    NSNotificationCenter *center=NSNotificationCenter.defaultCenter;
    [center addObserverForName:NSWindowDidResizeNotification object:app.window queue:nil usingBlock:^(NSNotification *n) {
        (void)n;
        if (app.focusTransition) {
            check(NSEqualSizes(page().bounds.size, original.size), "engine viewport stays stable during Focus transition");
            check(!page().hiddenOrHasHiddenAncestor, "live page remains visible");
            check(!app.pill.parentWindow, "accessory stays out of the Spaces transition");
        }
    }];
    [center addObserverForName:NSWindowDidEnterFullScreenNotification object:app.window queue:nil usingBlock:^(NSNotification *n) {
        (void)n;
        NSScreen *screen = app.window.screen;
        check(NSContainsRect(app.window.frame, NSInsetRect(screen.visibleFrame, 1, 1)), "Focus covers the usable screen");
        check(app.focusMode && NSEqualSizes(app.deck.frame.size,original.size),"full-screen page preserves dimensions");
        check(fabs(NSMidX(app.deck.frame)-NSMidX(app.window.contentView.bounds))<=1,"centered focus page");
        [app settings:nil];
        __block BOOL changedPage=NO;
        NSDate *deadline=[NSDate dateWithTimeIntervalSinceNow:15];
        [NSTimer scheduledTimerWithTimeInterval:.1 repeats:YES block:^(NSTimer *timer) {
            NSArray *colors=app.backdrop.colors;
            NSColor *color=[NSColor colorWithCGColor:(__bridge CGColorRef)colors.firstObject];
            color=[color colorUsingColorSpace:NSColorSpace.sRGBColorSpace];
            BOOL reduce=NSWorkspace.sharedWorkspace.accessibilityDisplayShouldReduceMotion;
            if (!changedPage && color.greenComponent-color.redComponent>.12) {
                check(colors.count==FocusStopCount,"perceptual gradient stops");
                check(reduce || [app.backdrop animationForKey:@"siteColors"].duration==6,"gentle first sample");
                changedPage=YES;
                [page() navigate:@"data:text/html,<title>Warm</title><body%20style='background:coral'>"];
            } else if (changedPage && color.redComponent-color.greenComponent>.12) {
                check(reduce || [app.backdrop animationForKey:@"siteColors"].duration==14,"slow retarget after navigation");
                check(app.preferences.isOnActiveSpace && app.window.isOnActiveSpace,"settings open on the Focus Space");
                [timer invalidate]; [app toggleFocus:nil];
            } else check(deadline.timeIntervalSinceNow>0,"gradient follows rendered page colours");
        }];
    }];
    [center addObserverForName:NSWindowDidExitFullScreenNotification object:app.window queue:nil usingBlock:^(NSNotification *n) {
        (void)n;
        dispatch_async(dispatch_get_main_queue(), ^{
            check(NSEqualRects(app.window.frame,original),"focus restores frame");
            shortcut(@"q");
        });
    }];
    [app toggleFocus:nil];
}
static BOOL near(CGFloat a, CGFloat b) { return fabs(a-b)<=1; }
static BOOL drawsText(CALayer *layer) {
    NSInteger w=CGRectGetWidth(layer.bounds)*2, h=CGRectGetHeight(layer.bounds)*2, bright=0;
    NSBitmapImageRep *rep=[[NSBitmapImageRep alloc] initWithBitmapDataPlanes:NULL pixelsWide:w pixelsHigh:h bitsPerSample:8
        samplesPerPixel:4 hasAlpha:YES isPlanar:NO colorSpaceName:NSDeviceRGBColorSpace bytesPerRow:0 bitsPerPixel:0];
    CGContextRef c=[NSGraphicsContext graphicsContextWithBitmapImageRep:rep].CGContext;
    CGContextSetRGBFillColor(c,0,0,0,1);
    CGContextFillRect(c,CGRectMake(0,0,w,h));
    CGContextScaleCTM(c,2,2);
    [layer renderInContext:c];
    for (NSInteger x=0;x<w;x++)
        for (NSInteger y=0;y<h;y++) bright+=[rep colorAtX:x y:y].brightnessComponent>.6;
    return bright>20;
}
static void viewportsTest(BOOL useChromium) {
    [app dismiss];
    check([shortAddress(@"http://[::1]:5173/app") isEqual:@"[::1]:5173/app"] &&
          [shortAddress(@"https://example.com:08080/") isEqual:@"example.com:08080"] &&
          [shortAddress(@"https://user:pw@example.com/a?b=1#c") isEqual:@"example.com/a?b=1#c"] &&
          [shortAddress(@"file:///Users/x/proto.html") isEqual:@"proto.html"] &&
          [shortAddress(@"data:text/html,x") isEqual:@"data:text/html,x"] && [shortAddress(@"about:blank") isEqual:@""],
          "address bars shorten addresses");
    for (NSString *key in @[@"isolateViewports",@"canvasMargin",@"snapViews",@"viewLayout"]) [NSUserDefaults.standardUserDefaults removeObjectForKey:key];
    if (useChromium) check(brow_new(true,true),"Chromium views test");
    [page() navigate:@"data:text/html,<title>start</title><body%20id=start>"];
    NSButton *open=prefsButton(app.pill.contentView,@selector(showViewports:),NSNotFound);
    check(open.image!=nil && NSMaxX(open.frame)<NSWidth(app.pill.frame) && [open.accessibilityLabel isEqual:@"Views"],"views button");
    __block int stage=0, trip=-1, shots=-1;
    NSView *(^openViews)(void)=^NSView *{
        [app.toolPopover close];
        app.toolPopover=nil;
        [open performClick:nil];
        check(app.toolPopover.shown,"views popover");
        return app.toolPopover.contentViewController.view;
    };
    void (^addView)(NSInteger)=^(NSInteger tag) {
        NSPopUpButton *add=(NSPopUpButton *)prefsButton(app.toolPopover.contentViewController.view,@selector(addView:),NSNotFound);
        check([add isKindOfClass:NSPopUpButton.class] && add.pullsDown && [add selectItemWithTag:tag],"Add View lists the presets and Custom Size");
        [NSApp sendAction:add.action to:add.target from:add];
        check(app.toolPopover.shown,"the popover stays open while views change");
    };
    void (^removeView)(NSInteger)=^(NSInteger index) {
        NSButton *remove=prefsButton(app.toolPopover.contentViewController.view,@selector(removeView:),index);
        check(remove && remove.accessibilityLabel.length,"each view has a remove button");
        [remove performClick:nil];
        check(app.toolPopover.shown,"the popover stays open while views change");
    };
    void (^change)(void (^)(void))=^(void (^edit)(void)) {
        openViews();
        edit();
        [app.toolPopover close];
    };
    Surface *surface=surfaceOf(page());
    __block NSRect system=app.window.frame;
    void (^canvasOK)(BOOL)=^(BOOL tidy) {
        NSArray<Tile *> *tiles=surface.subviews;
        NSRect area=canvasRect(surface.bounds), all=NSZeroRect;
        CGFloat foot=surface.bars?54:26, scale=NSWidth(tiles[0].frame)/tiles[0].record.size.width;
        check(app.canvas && !app.window.movable && NSEqualRects(app.window.frame,app.window.screen.visibleFrame),
              "with two or more views the window is the canvas");
        check(CGColorGetAlpha(app.window.contentView.layer.backgroundColor)==0 && app.window.contentView.layer.cornerRadius==0,"window is an invisible container");
        check(scale<=1.002,"a view shows at its layout size or smaller");
        for (Tile *tile in tiles) {
            NSRect f=tile.frame, block=NSMakeRect(NSMinX(f),NSMinY(f)-foot,NSWidth(f),NSHeight(f)+foot);
            NSSize size=tile.record.size;
            all=NSUnionRect(all,block);
            check(fabs(NSWidth(f)/size.width-scale)<.005 && fabs(NSHeight(f)/size.height-scale)<.005,"all views have the same scale");
            check(NSContainsRect(NSInsetRect(area,-1,-1),block),"views and their captions stay in the canvas");
            CALayer *caption=tile.caption;
            NSString *text=[(NSAttributedString *)((CATextLayer *)caption.sublayers.firstObject).string string];
            check(caption.hidden || ([text hasPrefix:tile.record.name] && near(CGRectGetMidX(caption.frame),NSMidX(f)) &&
                  CGRectGetMaxY(caption.frame)<NSMinY(f)),"caption names the view below its tile");
            check(fabs(NSWidth(tile.page.frame)-NSWidth(tile.bounds))<.01 &&
                  fabs(NSHeight(tile.page.frame)-NSHeight(tile.bounds))<.01,"page fills its tile");
            for (Tile *other in tiles) check(!tidy || other==tile || !NSIntersectsRect(other.frame,f),"tidy views do not overlap");
        }
        check(!tidy || (fabs(NSMidX(all)-NSMidX(area))<=2 && fabs(NSMidY(all)-NSMidY(area))<=2 &&
              (scale>.998 || NSWidth(all)>NSWidth(area)-8 || NSHeight(all)>NSHeight(area)-8)),"Tidy centres the views at the largest scale");
    };
    BOOL (^allShow)(NSString *)=^BOOL(NSString *mark) {
        BOOL all=YES;
        for (Tile *tile in surface.subviews) all&=[tile.page.address containsString:mark] && !tile.page.loading;
        return all;
    };
    NSDate *deadline=[NSDate dateWithTimeIntervalSinceNow:30];
    [NSTimer scheduledTimerWithTimeInterval:.1 repeats:YES block:^(NSTimer *timer) {
        check(deadline.timeIntervalSinceNow>0,stage==0 ? "page loads" : trip<3 ? "Back and Forward move all views to the same page"
              : stage<=2 ? "each engine lays out at its viewport size"
              : stage>=4 ? "all views follow a navigation in one view" : "a click reaches the scaled page at the correct point");
        NSArray<Tile *> *tiles=surface.subviews;
        if (stage==0) {
            if (trip<0) {
                if (![page().pageTitle isEqual:@"start"] || page().loading) return;
                [page() navigate:@"data:text/html,<body%20style='background:teal'><script>c='';onclick=e=>c='%20'+e.clientX+','+e.clientY;setInterval(()=>document.title=innerWidth+'x'+innerHeight+c,50)</script>"];
                trip=0;
                return;
            }
            if (![page().pageTitle containsString:@"x"]) return;
            system=app.window.frame;
            change(^{ addView(0); addView(1); addView(4); });
            check(surface.subviews.count==3 && currentPages().count==3,"one tile for each view");
            check(!app.manualLayout,"a new canvas has an automatic layout");
            canvasOK(YES);
            for (NSNumber *margin in @[@80,@0]) {
                [NSUserDefaults.standardUserDefaults setObject:margin forKey:@"canvasMargin"];
                [app syncViewports];
                check(NSMinX(canvasRect(surface.bounds))==margin.doubleValue,"the canvas has the margin");
                canvasOK(YES);
            }
            [NSUserDefaults.standardUserDefaults removeObjectForKey:@"canvasMargin"];
            [app syncViewports];
            canvasOK(YES);
            stage=1;
            return;
        }
        if (trip==0) {
            if (!allShow(@"teal")) return;
            check(app.pillBack.enabled && !app.pillForward.enabled,"a new grid takes the history of its first view");
            [app back:nil];
            trip=1;
            return;
        }
        if (trip==1) {
            if (!allShow(@"id=start")) return;
            check(!app.pillBack.enabled && app.pillForward.enabled,"Back moves a view that has no history of its own");
            [app forward:nil];
            trip=2;
            return;
        }
        if (trip==2) {
            if (!allShow(@"teal")) return;
            check(app.pillBack.enabled && !app.pillForward.enabled,"Forward returns all views to the same page");
            trip=3;
        }
        BOOL ready=YES;
        if (stage==4) {
            for (Tile *tile in tiles) ready&=[tile.page.address containsString:@"second"];
            if (!ready) return;
            stage=5;
        }
        for (NSUInteger i=0;i<tiles.count;i++) {
            int w=0,h=0,x=-9,y=-9;
            int parts=sscanf(tiles[i].page.pageTitle.UTF8String,"%dx%d %d,%d",&w,&h,&x,&y);
            ready&=parts>=2 && w==tiles[i].record.size.width && h==tiles[i].record.size.height;
            if (stage==3 && i==1) ready&=parts==4 && abs(x-w/2)<=2 && abs(y-h/2)<=2;
        }
        if (!ready && stage!=2) return;
        if (stage==1) {
            if (shots<0) {
                shots=0;
                NSButton *camera=prefsButton(app.pill.contentView,@selector(captureView:),NSNotFound);
                check(camera.image!=nil && camera==app.pillCapture && NSMaxX(camera.frame)<NSWidth(app.pill.frame),"capture button");
                [app.window makeKeyWindow];
                [camera performClick:nil];
                check(app.picker && app.picker.window==app.window,"with two or more views the capture button waits for a click on a view");
                [camera performClick:nil];
                check(!app.picker,"a second click on the capture button stops the selection");
                CGFloat k=app.window.backingScaleFactor;
                for (Tile *tile in tiles) {
                    NSSize size=tile.record.size;
                    [tile.page capturePage:^(NSImage *image) {
                        NSImageRep *rep=image.representations.firstObject;
                        check(image && near(image.size.width,size.width) && near(image.size.height,size.height) &&
                              fabs(rep.pixelsWide-size.width*k)<=2 && fabs(rep.pixelsHigh-size.height*k)<=2,
                              "a capture has the layout size of its view at the display resolution");
                        shots++;
                    }];
                }
                return;
            }
            if (shots<(int)tiles.count) return;
            [app.window makeKeyWindow];
            stage=2;
            return;
        }
        if (stage==2) {
            NSRect f=[tiles[1] convertRect:tiles[1].bounds toView:nil];
            for (NSNumber *type in @[@(NSEventTypeLeftMouseDown),@(NSEventTypeLeftMouseUp)])
                [NSApp sendEvent:[NSEvent mouseEventWithType:type.integerValue location:NSMakePoint(NSMidX(f),NSMidY(f))
                    modifierFlags:0 timestamp:NSProcessInfo.processInfo.systemUptime windowNumber:app.window.windowNumber
                    context:nil eventNumber:1 clickCount:1 pressure:1]];
            stage=3;
            return;
        }
        if (stage==3) {
            [tiles[1].page navigate:@"data:text/html,<body%20id=second%20style='background:coral'><script>setInterval(()=>document.title=innerWidth+'x'+innerHeight,50)</script>"];
            stage=4;
            return;
        }
        if (stage++<10) return;
        [timer invalidate];
        Tile *first=tiles[1], *second=tiles[0], *third=tiles[2];
        NSMutableArray<NSValue *> *tidied=[NSMutableArray array];
        for (Tile *tile in tiles) [tidied addObject:[NSValue valueWithRect:tile.frame]];
        NSRect canvas=canvasRect(surface.bounds), home=first.frame;
        CGFloat foot=surface.bars?54:26;
        check(!first.caption.hidden,"caption shows for the drag");
        __block NSPoint grip=NSMakePoint(CGRectGetMidX(first.caption.frame),CGRectGetMidY(first.caption.frame));
        void (^mouse)(NSEventType,CGFloat,CGFloat)=^(NSEventType type,CGFloat x,CGFloat y) {
            [NSApp sendEvent:[NSEvent mouseEventWithType:type
                location:[surface convertPoint:NSMakePoint(grip.x+x,grip.y+y) toView:nil]
                modifierFlags:0 timestamp:NSProcessInfo.processInfo.systemUptime windowNumber:app.window.windowNumber
                context:nil eventNumber:1 clickCount:1 pressure:1]];
        };
        void (^move)(CGFloat,CGFloat)=^(CGFloat x,CGFloat y) {
            grip=NSMakePoint(NSMidX([surface handle:first]),NSMidY([surface handle:first]));
            mouse(NSEventTypeLeftMouseDown,0,0);
            mouse(NSEventTypeLeftMouseDragged,x/2,y/2);
            mouse(NSEventTypeLeftMouseDragged,x,y);
            mouse(NSEventTypeLeftMouseUp,x,y);
        };
        mouse(NSEventTypeLeftMouseDown,0,0);
        mouse(NSEventTypeLeftMouseDragged,2,0);
        check(surface.held==first && NSEqualRects(first.frame,home),"a small movement does not lift the view");
        CGFloat dx=round(NSMidX(canvas)-NSWidth(home)/2)-NSMinX(home), dy=round(NSMidY(canvas)-(NSHeight(home)-foot)/2)-NSMinY(home);
        mouse(NSEventTypeLeftMouseDragged,dx,dy);
        check(near(NSMinX(first.frame),NSMinX(home)+dx) && near(NSMinY(first.frame),NSMinY(home)+dy) &&
              near(CGRectGetMidX(first.caption.frame),NSMidX(first.frame)),"the view and its caption move with the pointer");
        mouse(NSEventTypeLeftMouseUp,dx,dy);
        check(near(NSMinX(first.frame),NSMinX(home)+dx) && near(NSMinY(first.frame),NSMinY(home)+dy) && app.manualLayout &&
              !surface.held && page()==second.page,"a drop keeps the view at the drop position");
        check([[app.viewports valueForKey:@"name"] isEqual:@[@"iPhone",@"iPhone Duo",@"Desktop"]] && surface.subviews[1]==first,
              "a drop does not change the order of the views");
        check([surface stacked].lastObject==first && first.layer.zPosition>second.layer.zPosition &&
              first.layer.zPosition>third.layer.zPosition,"the moved view is in front");
        check([first.page.pageTitle hasPrefix:@"466x678"],"a moved view keeps its page and its size");
        canvasOK(NO);
        move(-10000,10000);
        check(near(NSMinX(first.frame),NSMinX(canvas)) && near(NSMaxY(first.frame),NSMaxY(canvas)),
              "a drop outside the canvas keeps the view at the edge of the canvas");
        canvasOK(NO);
        [NSUserDefaults.standardUserDefaults setBool:YES forKey:@"snapViews"];
        move(37,-53);
        check(NSMinX(first.frame)-NSMinX(canvas)==48 && NSMaxY(canvas)-NSMaxY(first.frame)==48,"snap puts the view on the 24 point grid");
        [NSUserDefaults.standardUserDefaults removeObjectForKey:@"snapViews"];
        NSRect placed=first.frame;
        grip=NSMakePoint(CGRectGetMidX(first.caption.frame),CGRectGetMidY(first.caption.frame));
        mouse(NSEventTypeLeftMouseDown,0,0);
        mouse(NSEventTypeLeftMouseUp,0,0);
        check(NSEqualRects(first.frame,placed),"a click on a caption does not move a view");
        for (NSUInteger turn=0;turn<2;turn++) {
            NSRect mark=[surface turnRect:first];
            grip=NSMakePoint(NSMidX(mark),NSMidY(mark));
            mouse(NSEventTypeLeftMouseDown,0,0);
            mouse(NSEventTypeLeftMouseUp,0,0);
            NSSize want=turn ? NSMakeSize(466,678) : NSMakeSize(678,466);
            check(NSEqualSizes(first.record.size,want) && [first.record.name isEqual:@"iPhone Duo"] && !surface.held &&
                  (NSWidth(first.frame)>NSHeight(first.frame))==!turn,
                  turn ? "a second click on the rotate mark changes the view back to portrait"
                       : "a click on the rotate mark of a caption changes the view to landscape");
            canvasOK(NO);
        }
        [app tidy:nil];
        BOOL restored=!app.manualLayout;
        for (NSUInteger i=0;i<tiles.count;i++) restored&=NSEqualRects(tiles[i].frame,tidied[i].rectValue);
        check(restored,"Tidy puts the moved views back");
        canvasOK(YES);
        NSButton *(^syncBox)(void)=^{ return prefsButton(app.toolPopover.contentViewController.view,@selector(toggleViewportSync:),NSNotFound); };
        [open performClick:nil];
        [syncBox() performClick:nil];
        [app.toolPopover close];
        check(page()==second.page && surface.selected==second,"a different page in each view selects one view");
        NSPoint inside=[surface convertPoint:NSMakePoint(NSMidX(first.frame),NSMidY(first.frame)) toView:nil];
        for (NSNumber *type in @[@(NSEventTypeLeftMouseDown),@(NSEventTypeLeftMouseUp)])
            [NSApp sendEvent:[NSEvent mouseEventWithType:type.integerValue location:inside modifierFlags:0
                timestamp:NSProcessInfo.processInfo.systemUptime windowNumber:app.window.windowNumber
                context:nil eventNumber:1 clickCount:1 pressure:1]];
        check(page()==first.page && surface.selected==first &&
              CGColorEqualToColor(first.caption.backgroundColor,captionColor(YES)) &&
              CGColorEqualToColor(second.caption.backgroundColor,captionColor(NO)),"a click in a view selects it");
        check(targetTiles().count==1 && targetTiles().firstObject==first,"Back, Forward and Reload act on the selected view only");
        check(surface.bars && !first.bar.hidden && !second.bar.hidden && !third.bar.hidden &&
              CGRectGetMaxY(first.bar.frame)<CGRectGetMinY(first.caption.frame),"an address bar shows under each view");
        check(drawsText(first.bar) && drawsText(second.bar) && drawsText(third.bar),"each address bar shows its address");
        NSPoint barPoint=[surface convertPoint:NSMakePoint(CGRectGetMidX(second.bar.frame),CGRectGetMidY(second.bar.frame)) toView:nil];
        for (NSNumber *type in @[@(NSEventTypeLeftMouseDown),@(NSEventTypeLeftMouseUp)])
            [NSApp sendEvent:[NSEvent mouseEventWithType:type.integerValue location:barPoint modifierFlags:0
                timestamp:NSProcessInfo.processInfo.systemUptime windowNumber:app.window.windowNumber
                context:nil eventNumber:1 clickCount:1 pressure:1]];
        NSTextView *barEditor=(NSTextView *)app.barEditor.currentEditor;
        check(page()==second.page && app.barEditor.superview && barEditor,"a click on an address bar edits that view");
        check(!app.barEditor.cell.wraps && app.barEditor.cell.scrollable && NSMinX(barEditor.superview.bounds)>0,
              "a long address stays on one line and shows its end");
        [barEditor doCommandBySelector:@selector(cancelOperation:)];
        check(!app.barEditor.superview && [second.address containsString:@"id=second"],"Escape cancels a view address edit");
        barPoint=[surface convertPoint:NSMakePoint(CGRectGetMidX(first.bar.frame),CGRectGetMidY(first.bar.frame)) toView:nil];
        for (NSNumber *type in @[@(NSEventTypeLeftMouseDown),@(NSEventTypeLeftMouseUp)])
            [NSApp sendEvent:[NSEvent mouseEventWithType:type.integerValue location:barPoint modifierFlags:0
                timestamp:NSProcessInfo.processInfo.systemUptime windowNumber:app.window.windowNumber
                context:nil eventNumber:1 clickCount:1 pressure:1]];
        barEditor=(NSTextView *)app.barEditor.currentEditor;
        check(page()==first.page && barEditor,"the address bar edits the view under it");
        NSPoint gap=[surface convertPoint:NSMakePoint(NSMidX(surface.bounds),NSMaxY(surface.bounds)-40) toView:nil];
        for (NSNumber *type in @[@(NSEventTypeLeftMouseDown),@(NSEventTypeLeftMouseUp)])
            [NSApp sendEvent:[NSEvent mouseEventWithType:type.integerValue location:gap modifierFlags:0
                timestamp:NSProcessInfo.processInfo.systemUptime windowNumber:app.window.windowNumber
                context:nil eventNumber:1 clickCount:1 pressure:1]];
        check(!app.barEditor.superview && page()==first.page && app.window.firstResponder!=app.window,
              "a click outside the address bar ends the edit and gives focus back to the page");
        for (NSNumber *type in @[@(NSEventTypeLeftMouseDown),@(NSEventTypeLeftMouseUp)])
            [NSApp sendEvent:[NSEvent mouseEventWithType:type.integerValue location:barPoint modifierFlags:0
                timestamp:NSProcessInfo.processInfo.systemUptime windowNumber:app.window.windowNumber
                context:nil eventNumber:1 clickCount:1 pressure:1]];
        [app.window setFrame:NSInsetRect(app.window.frame,10,10) display:YES];
        check(!app.barEditor.superview,"resizing the window ends the edit");
        [app fitCanvas];
        canvasOK(NO);
        for (NSNumber *type in @[@(NSEventTypeLeftMouseDown),@(NSEventTypeLeftMouseUp)])
            [NSApp sendEvent:[NSEvent mouseEventWithType:type.integerValue location:
                [surface convertPoint:NSMakePoint(CGRectGetMidX(first.bar.frame),CGRectGetMidY(first.bar.frame)) toView:nil]
                modifierFlags:0 timestamp:NSProcessInfo.processInfo.systemUptime windowNumber:app.window.windowNumber
                context:nil eventNumber:1 clickCount:1 pressure:1]];
        barEditor=(NSTextView *)app.barEditor.currentEditor;
        check(barEditor!=nil,"the address bar edits again after a resize");
        [barEditor insertText:@"127.0.0.1:9/own" replacementRange:NSMakeRange(0,barEditor.string.length)];
        [barEditor doCommandBySelector:@selector(insertNewline:)];
        check(!app.barEditor.superview && [first.address containsString:@"127.0.0.1:9/own"] &&
              [second.address containsString:@"id=second"] && [third.address containsString:@"id=second"],
              "Return in an address bar loads only that view");
        navigate(@"data:text/html,<body%20id=own>");
        check([first.address containsString:@"id=own"] && [second.address containsString:@"id=second"] &&
              [third.address containsString:@"id=second"],
              "the address field loads only the selected view");
        [third.page navigate:@"data:text/html,<body%20id=link>"];
        NSDate *loaded=[NSDate dateWithTimeIntervalSinceNow:20];
        [NSTimer scheduledTimerWithTimeInterval:.1 repeats:YES block:^(NSTimer *wait) {
            check(loaded.timeIntervalSinceNow>0,"the selected view loads its own page");
            if (![first.page.address containsString:@"id=own"] || ![third.page.address containsString:@"id=link"]) return;
            [wait invalidate];
            [app syncPillNavigation:nil];
            check([second.page.address containsString:@"id=second"] && [second.address containsString:@"id=second"] &&
                  [first.address containsString:@"id=own"] && [third.address containsString:@"id=link"],
                  "a navigation in one view leaves the other views on their pages");
            NSRect shownAt=first.frame, shownThird=third.frame;
            [app togglePill:nil];
            check(NSEqualRects(first.frame,shownAt) && NSEqualRects(third.frame,shownThird),"hiding the toolbar does not move the views");
            check(!surface.bars && first.bar.hidden && second.bar.hidden && third.bar.hidden && first.caption.hidden &&
                  second.caption.hidden && third.caption.hidden,"hiding the toolbar hides the address bars and the labels");
            [app togglePill:nil];
            check(surface.bars && !first.bar.hidden && !first.caption.hidden,"showing the toolbar shows the address bars and the labels");
            Tile *lead=(Tile *)page().superview;
            NSRect barWas=lead.bar.frame, area=canvasRect(surface.bounds);
            CGFloat mx=NSMaxX(area)-NSMaxX(lead.frame)>=12 ? 12 : -12, my=NSMaxY(area)-NSMaxY(lead.frame)>=12 ? 12 : -12;
            NSPoint hold=NSMakePoint(CGRectGetMidX(lead.caption.frame),CGRectGetMidY(lead.caption.frame));
            void (^drag)(NSEventType,CGFloat)=^(NSEventType type,CGFloat d) {
                [NSApp sendEvent:[NSEvent mouseEventWithType:type location:[surface convertPoint:NSMakePoint(hold.x+mx*d,hold.y+my*d) toView:nil]
                    modifierFlags:0 timestamp:NSProcessInfo.processInfo.systemUptime windowNumber:app.window.windowNumber
                    context:nil eventNumber:1 clickCount:1 pressure:1]];
            };
            drag(NSEventTypeLeftMouseDown,0);
            drag(NSEventTypeLeftMouseDragged,1);
            check(near(CGRectGetMinX(lead.bar.frame),CGRectGetMinX(barWas)+mx) && near(CGRectGetMinY(lead.bar.frame),CGRectGetMinY(barWas)+my),
                  "an address bar moves with its view");
            drag(NSEventTypeLeftMouseUp,1);
            check(page()==lead.page && near(CGRectGetMinX(lead.bar.frame),CGRectGetMinX(barWas)+mx) &&
                  near(CGRectGetMidX(lead.bar.frame),NSMidX(lead.frame)) && CGRectGetMaxY(lead.bar.frame)<CGRectGetMinY(lead.caption.frame),
                  "an address bar settles under its view at the drop position");
            [app newTab:nil];
            [app dismiss];
            Surface *opened=surfaceOf(page());
            check(opened!=surface && opened.subviews.count==3 && opened.bars,"a new tab has a tile for each view");
            navigate(@"data:text/html,<body%20id=fresh>");
            BOOL everywhere=YES;
            for (Tile *tile in opened.subviews) everywhere&=[tile.address containsString:@"id=fresh"];
            check(everywhere,"a new tab loads its address in every view");
            navigate(@"data:text/html,<body%20id=later>");
            check([((Tile *)page().superview).address containsString:@"id=later"] &&
                  [((Tile *)opened.subviews.lastObject).address containsString:@"id=fresh"],
                  "after the first load the address field loads only the selected view");
            brow_close_tab();
            check(surfaceOf(page())==surface && page()==lead.page,"closing the new tab returns to the selected view");
            [app newTab:nil];
            [app dismiss];
            [open performClick:nil];
            [syncBox() performClick:nil];
            [app.toolPopover close];
            check(surfaceOf(page())!=surface && !surfaceOf(page()).bars && surface.apart,"the switch changes the tab that shows");
            brow_close_tab();
            check(surfaceOf(page())==surface && !surface.selected && !surface.apart && page()==second.page,
                  "the same page in all views clears the selection in a tab that was not showing");
            NSDate *followed=[NSDate dateWithTimeIntervalSinceNow:20];
            [NSTimer scheduledTimerWithTimeInterval:.1 repeats:YES block:^(NSTimer *all) {
                check(followed.timeIntervalSinceNow>0,"the same page in all views loads the selected page everywhere");
                if (!allShow(@"id=own")) return;
                [all invalidate];
                check(app.pillBack.enabled && !app.pillForward.enabled,"the shared page is a new entry in the history of the grid");
                [app back:nil];
                NSDate *stepped=[NSDate dateWithTimeIntervalSinceNow:20];
                __block BOOL returned=NO;
                [NSTimer scheduledTimerWithTimeInterval:.1 repeats:YES block:^(NSTimer *step) {
                check(stepped.timeIntervalSinceNow>0,"Back and Forward keep views with different histories on the same page");
                if (!returned) {
                    if (!allShow(@"id=second")) return;
                    check(app.pillBack.enabled && app.pillForward.enabled,"Back goes to the last page that all views showed");
                    [app forward:nil];
                    returned=YES;
                    return;
                }
                if (!allShow(@"id=own")) return;
                [step invalidate];
                check(app.pillBack.enabled && !app.pillForward.enabled,"Forward goes to the shared page again");
                change(^{ removeView(1); });
                check(surface.subviews.count==2 && surface.subviews[0]==second && surface.subviews[1]==third && page()==second.page,
                      "a removed view leaves the other views and their pages in place");
                canvasOK(NO);
                change(^{ removeView(1); });
                check(surface.subviews.count==1 && !app.canvas && app.window.movable && NSEqualRects(app.window.frame,system) &&
                      NSContainsRect(surface.bounds,surface.subviews[0].frame) && !app.manualLayout,
                      "one view returns the system window frame");
                change(^{ removeView(0); });
                check(NSEqualRects(app.window.frame,system),"no views keeps the system window frame");
                check(surface.subviews.count==1 && NSEqualRects(surface.subviews[0].frame,surface.bounds) &&
                      NSEqualSizes(page().bounds.size,app.deck.bounds.size) && surface.subviews[0].layer.cornerRadius==0 &&
                      ((Tile *)surface.subviews[0]).caption.hidden &&
                      CGColorGetAlpha(app.window.contentView.layer.backgroundColor)==1 && app.window.contentView.layer.cornerRadius==24,
                      "no views restores the full page");
                NSUserDefaults *defaults=NSUserDefaults.standardUserDefaults;
                NSView *body=openViews();
                SizeSlider *(^marginSlider)(NSView *)=^SizeSlider *(NSView *in) {
                    for (SizeSlider *each in in.subviews) if ([each isKindOfClass:SizeSlider.class]) return each;
                    return nil;
                };
                SizeSlider *margin=marginSlider(body);
                NSButton *snap=prefsButton(body,@selector(toggleSnap:),NSNotFound), *tidy=prefsButton(body,@selector(tidy:),NSNotFound);
                check(snap && tidy && margin && !snap.enabled && !tidy.enabled && !margin.enabled && margin.maximum==200 &&
                      margin.accessibilityLabel.length && tidy.accessibilityLabel.length,
                      "snap, margin and Tidy are off with fewer than two views");
                CGFloat tall=NSHeight(body.frame);
                addView(0);
                addView(0);
                NSArray<Tile *> *pair=surface.subviews;
                check(app.viewports.count==2 && pair.count==2 && pair[0].page!=pair[1].page && pair[0].record!=pair[1].record &&
                      [[app.viewports valueForKey:@"name"] isEqual:@[@"iPhone",@"iPhone"]] && app.canvas,
                      "the same preset two times gives two views with their own pages");
                for (NSUInteger turn=0;turn<2;turn++) {
                    NSButton *rotate=prefsButton(body,@selector(rotateView:),1);
                    check(rotate.accessibilityLabel.length>0,"each row has a rotate button");
                    [rotate performClick:nil];
                    NSSize want=turn ? NSMakeSize(402,874) : NSMakeSize(874,402);
                    check(NSEqualSizes(app.viewports[1].size,want) && NSEqualSizes(app.viewports[0].size,NSMakeSize(402,874)) &&
                          [app.viewports[1].name isEqual:@"iPhone"] &&
                          ((NSTextField *)findView(body,@"views.width",1)).integerValue==want.width &&
                          ((NSTextField *)findView(body,@"views.height",1)).integerValue==want.height,
                          turn ? "a second click on the rotate button changes the view back to portrait"
                               : "the rotate button changes one view to landscape and keeps its name");
                }
                check(NSHeight(body.frame)>tall && NSEqualSizes(app.toolPopover.contentSize,body.frame.size) &&
                      prefsButton(body,@selector(removeView:),1) && prefsButton(body,@selector(toggleSnap:),NSNotFound).enabled &&
                      prefsButton(body,@selector(tidy:),NSNotFound).enabled && marginSlider(body).enabled,
                      "the popover grows with a row for each view and turns on snap, margin and Tidy");
                addView(-1);
                Viewport *custom=app.viewports.lastObject;
                NSTextField *width=(NSTextField *)findView(body,@"views.width",2), *height=(NSTextField *)findView(body,@"views.height",2);
                NSTextView *editor=(NSTextView *)width.currentEditor;
                check(app.viewports.count==3 && [custom.name isEqual:@"Custom"] && NSEqualSizes(custom.size,NSMakeSize(800,600)) && editor,
                      "Custom Size adds a view of 800 × 600 and selects its width");
                [editor insertText:@"1" replacementRange:NSMakeRange(0,editor.string.length)];
                check(custom.size.width==800 && [editor.string isEqual:@"1"],"a width that does not fit yet is ignored and its text stays");
                [editor insertText:@"99999" replacementRange:NSMakeRange(0,editor.string.length)];
                check(custom.size.width==4000 && [editor.string isEqual:@"4000"],"a width that is too large becomes the largest width");
                [editor insertText:@"1024" replacementRange:NSMakeRange(0,editor.string.length)];
                [editor doCommandBySelector:@selector(insertTab:)];
                editor=(NSTextView *)height.currentEditor;
                check(editor!=nil,"Tab moves from the width field to the height field");
                [editor insertText:@"700" replacementRange:NSMakeRange(0,editor.string.length)];
                check(NSEqualSizes(custom.size,NSMakeSize(1024,700)) && ((Tile *)surface.subviews[2]).record==custom &&
                      NSWidth(surface.subviews[2].frame)/NSHeight(surface.subviews[2].frame)>1.4,"a size field changes the size of its view at once");
                [editor doCommandBySelector:@selector(insertBacktab:)];
                check(width.currentEditor!=nil && height.integerValue==700,"Shift-Tab moves back to the width field");
                NSTextField *phone=(NSTextField *)findView(body,@"views.width",0);
                [phone selectText:nil];
                editor=(NSTextView *)phone.currentEditor;
                [editor insertText:@"500" replacementRange:NSMakeRange(0,editor.string.length)];
                check([app.viewports[0].name isEqual:@"Custom"] && [((NSTextField *)findView(body,@"views.name",0)).stringValue isEqual:@"Custom"],
                      "a preset view with a different size is named Custom");
                [editor insertText:@"402" replacementRange:NSMakeRange(0,editor.string.length)];
                check([app.viewports[0].name isEqual:@"iPhone"],"a view at the size of a preset takes the name of that preset");
                [body.window makeFirstResponder:nil];
                [app.toolPopover close];
                navigate(@"data:text/html,<body%20id=sizes><script>setInterval(()=>document.title=innerWidth+'x'+innerHeight,50)</script>");
                void (^dragBy)(Tile *,CGFloat,CGFloat)=^(Tile *tile,CGFloat x,CGFloat y) {
                    NSPoint grip=NSMakePoint(NSMidX([surface handle:tile]),NSMidY([surface handle:tile]));
                    NSArray<NSNumber *> *types=@[@(NSEventTypeLeftMouseDown),@(NSEventTypeLeftMouseDragged),@(NSEventTypeLeftMouseDragged),@(NSEventTypeLeftMouseUp)];
                    for (NSUInteger i=0;i<types.count;i++)
                        [NSApp sendEvent:[NSEvent mouseEventWithType:types[i].integerValue
                            location:[surface convertPoint:NSMakePoint(grip.x+x*MIN(i,2)/2,grip.y+y*MIN(i,2)/2) toView:nil]
                            modifierFlags:0 timestamp:NSProcessInfo.processInfo.systemUptime windowNumber:app.window.windowNumber
                            context:nil eventNumber:1 clickCount:1 pressure:1]];
                };
                NSDate *sized=[NSDate dateWithTimeIntervalSinceNow:20];
                [NSTimer scheduledTimerWithTimeInterval:.1 repeats:YES block:^(NSTimer *wait) {
                    check(sized.timeIntervalSinceNow>0,"a custom size lays out at that size");
                    BOOL ready=YES;
                    for (Tile *tile in surface.subviews) {
                        int w=0,h=0;
                        ready&=[tile.page.address containsString:@"id=sizes"] && sscanf(tile.page.pageTitle.UTF8String,"%dx%d",&w,&h)==2 &&
                            w==tile.record.size.width && h==tile.record.size.height;
                    }
                    if (!ready) return;
                    [wait invalidate];
                    canvasOK(YES);
                    NSView *panel=openViews();
                    SizeSlider *slider=marginSlider(panel);
                    check(slider.value==24,"the margin slider shows the margin");
                    [slider accessibilityPerformIncrement];
                    check(canvasMargin()==34 && [defaults integerForKey:@"canvasMargin"]==34 && NSMinX(canvasRect(surface.bounds))==34,
                          "the margin slider sets the margin of the canvas at once");
                    canvasOK(YES);
                    NSUInteger rows=app.rows;
                    [app applyMargin:200];
                    check(rows && app.rows==rows && !app.manualLayout,"a margin change keeps the rows of an automatic layout");
                    canvasOK(YES);
                    [app applyMargin:24];
                    check(app.rows==rows,"the rows stay when the margin goes back");
                    canvasOK(YES);
                    [app.toolPopover close];
                    [app.window makeKeyWindow];
                    Tile *moved=surface.subviews[2];
                    dragBy(moved,37,-53);
                    check(app.manualLayout,"a drag makes the layout manual");
                    NSArray<Tile *> *held=surface.subviews;
                    NSRect before[3]={held[0].frame,held[1].frame,held[2].frame};
                    CGFloat full=app.viewScale;
                    [app applyMargin:200];
                    CGFloat part=app.viewScale/full;
                    check(app.manualLayout && part<1,"a larger margin keeps a manual layout and makes the views smaller");
                    canvasOK(NO);
                    for (NSUInteger i=1;i<3;i++)
                        check(fabs(NSMinX(held[i].frame)-NSMinX(held[0].frame)-(NSMinX(before[i])-NSMinX(before[0]))*part)<=2 &&
                              fabs(NSMaxY(held[i].frame)-NSMaxY(held[0].frame)-(NSMaxY(before[i])-NSMaxY(before[0]))*part)<=2,
                              "the views keep their arrangement when they become smaller");
                    [app applyMargin:24];
                    for (NSUInteger i=0;i<3;i++)
                        check(NSEqualRects(held[i].frame,before[i]) && app.viewScale==full,"the layout comes back when the margin goes back");
                    panel=openViews();
                    [prefsButton(panel,@selector(toggleSnap:),NSNotFound) performClick:nil];
                    NSRect area=canvasRect(surface.bounds);
                    BOOL grid=[defaults boolForKey:@"snapViews"];
                    for (Tile *tile in surface.subviews)
                        grid&=fmod(NSMinX(tile.frame)-NSMinX(area),24)==0 && fmod(NSMaxY(area)-NSMaxY(tile.frame),24)==0;
                    check(grid,"Snap to grid sets its key and puts each view on the grid");
                    canvasOK(NO);
                    [prefsButton(panel,@selector(toggleSnap:),NSNotFound) performClick:nil];
                    check(![defaults boolForKey:@"snapViews"],"clearing Snap to grid clears its key");
                    [app.toolPopover close];
                    NSDictionary *saved=[defaults dictionaryForKey:@"viewLayout"];
                    NSArray *list=saved[@"views"];
                    check([saved[@"manual"] boolValue] && list.count==3 && [list[2][@"name"] isEqual:@"Custom"] &&
                          [list[2][@"width"] doubleValue]==1024 && [list[2][@"height"] doubleValue]==700 &&
                          [list[2][@"x"] doubleValue]==moved.record.at.x && [list[2][@"y"] doubleValue]==moved.record.at.y,
                          "the views and the manual layout are saved");
                    NSMutableArray<NSValue *> *frames=[NSMutableArray array];
                    for (Tile *tile in surface.subviews) [frames addObject:[NSValue valueWithRect:tile.frame]];
                    restoreViews();
                    [app syncViewports];
                    BOOL same=app.manualLayout && surface.subviews.count==3 &&
                        [[app.viewports valueForKey:@"name"] isEqual:@[@"iPhone",@"iPhone",@"Custom"]];
                    for (NSUInteger i=0;i<frames.count && same;i++) same&=NSEqualRects(surface.subviews[i].frame,frames[i].rectValue);
                    check(same,"a saved layout comes back with its sizes, positions and manual layout");
                    NSMutableArray *far=[list mutableCopy];
                    NSMutableDictionary *item=[far[0] mutableCopy], *layout=[saved mutableCopy];
                    item[@"x"]=@99999;
                    item[@"y"]=@-500;
                    far[0]=item;
                    layout[@"views"]=far;
                    [defaults setObject:layout forKey:@"viewLayout"];
                    restoreViews();
                    [app syncViewports];
                    canvasOK(NO);
                    check(app.manualLayout && NSMaxX(surface.subviews[0].frame)==NSMaxX(area) && NSMaxY(surface.subviews[0].frame)==NSMaxY(area),
                          "a saved position outside the canvas comes back inside");
                    panel=openViews();
                    [prefsButton(panel,@selector(tidy:),NSNotFound) performClick:nil];
                    check(!app.manualLayout && ![[defaults dictionaryForKey:@"viewLayout"][@"manual"] boolValue],
                          "the Tidy button makes the layout automatic again");
                    canvasOK(YES);
                    CGFloat high=NSHeight(panel.frame);
                    removeView(2);
                    check(app.viewports.count==2 && surface.subviews.count==2 && NSHeight(panel.frame)<high &&
                          !prefsButton(panel,@selector(removeView:),2) && NSEqualSizes(app.toolPopover.contentSize,panel.frame.size),
                          "a removed view leaves the canvas and the popover");
                    canvasOK(YES);
                    removeView(1);
                    removeView(0);
                    check(!app.viewports.count && !app.canvas && NSEqualRects(app.window.frame,system) &&
                          ![[defaults dictionaryForKey:@"viewLayout"][@"views"] count] &&
                          !prefsButton(panel,@selector(toggleSnap:),NSNotFound).enabled,"removing all views gives back the system window");
                    [app.toolPopover close];
                    shortcut(@"q");
                }];
                }];
            }];
        }];
    }];
}
static void smoke(void) {
    if ([NSUserDefaults.standardUserDefaults boolForKey:@"TestToolbar"]) {
        NSRect screen = app.window.screen.visibleFrame, start = app.window.frame;
        check(NSWidth(start) == MIN(1200, NSWidth(screen)) && NSHeight(start) == MIN(800, NSHeight(screen)), "startup size");
        check(fabs(NSMidX(start)-NSMidX(screen)) <= 1 && fabs(NSMidY(start)-NSMidY(screen)) <= 1, "startup centre");
        check(app.pill.visible && app.pill.parentWindow == app.window, "visible child toolbar");
        NSView *controls = app.pill.contentView;
        [app.pillAddress performClick:nil];
        NSTextView *addressEditor = (NSTextView *)app.pillEditor.currentEditor;
        check(addressEditor && !app.pillEditor.hidden, "address edits in pill");
        [addressEditor insertText:@"https://example.org/demo" replacementRange:NSMakeRange(0, addressEditor.string.length)];
        [addressEditor doCommandBySelector:@selector(cancelOperation:)];
        check(app.pillEditor.hidden && !app.pillAddress.hidden, "Escape cancels inline editing");
        NSButton *geometry = prefsButton(controls, @selector(quickGeometry:), NSNotFound);
        check(geometry.image != nil, "geometry button");
        [geometry performClick:nil];
        check(app.toolPopover.shown && app.quickFields.count == 4, "geometry popover");
        [app.quickFields[0] selectText:nil];
        NSTextView *editor = (NSTextView *)app.quickFields[0].currentEditor;
        check(editor != nil, "geometry popover accepts keyboard input");
        [editor insertText:@"640" replacementRange:NSMakeRange(0, editor.string.length)];
        check(NSWidth(app.window.frame) == 640 && app.toolPopover.shown, "popover resizes live");
        [editor insertText:@"99999" replacementRange:NSMakeRange(0, editor.string.length)];
        check(NSWidth(app.window.frame) == NSWidth(screen) && editor.string.integerValue == NSWidth(screen), "a width that is too large snaps to the screen width");
        [editor insertText:@"640" replacementRange:NSMakeRange(0, editor.string.length)];
        SizeSlider *slider = nil;
        for (SizeSlider *view in app.toolPopover.contentViewController.view.subviews)
            if ([view isKindOfClass:SizeSlider.class] && !view.index) slider = view;
        check(slider && slider.value == 640 && slider.maximum == NSWidth(screen) && slider.minimum == app.window.minSize.width, "width slider follows the frame");
        [slider accessibilityPerformIncrement];
        check(NSWidth(app.window.frame) == 650 && editor.string.integerValue == 650, "slider resizes the window and updates the field");
        [editor insertText:@"640" replacementRange:NSMakeRange(0, editor.string.length)];
        [editor doCommandBySelector:@selector(insertTab:)];
        check(app.quickFields[1].currentEditor != nil, "popover tab order");
        [app.toolPopover close];
        check(app.pill.firstResponder == app.pill, "closed popover leaves no editor in the toolbar panel");
        check(!prefsButton(controls, @selector(windowSettings:), NSNotFound) && !prefsButton(controls, @selector(fillWindow:), NSNotFound) &&
              !prefsButton(controls, @selector(toggleFullScreen:), NSNotFound), "toolbar omits window settings, fill and full screen");
        NSButton *hide = prefsButton(controls, @selector(togglePill:), NSNotFound);
        check(hide.imagePosition == NSImageOnly && NSWidth(hide.frame) == 32, "hide button shows no shortcut text");
        [geometry performClick:nil];
        [prefsButton(app.toolPopover.contentViewController.view, @selector(windowSettings:), NSNotFound) performClick:nil];
        check(app.preferences.visible && [app.section isEqual:@"Window"], "window settings deep link");
        [app.preferences close];
        [app fillWindow:nil];
        check(NSEqualRects(app.window.frame, screen) && NSContainsRect(screen, app.pill.frame), "fill keeps toolbar on display");
        [app.window setFrame:NSMakeRect(NSMinX(screen)+20,NSMidY(screen),640,300) display:YES];
        [prefsButton(controls, @selector(centreWindow:), NSNotFound) performClick:nil];
        check(fabs(NSMidX(app.window.frame)-NSMidX(screen)) <= 1 && fabs(NSMidY(app.window.frame)-NSMidY(screen)) <= 1, "centre action");
        check(fabs(NSMidX(app.window.frame)-NSMidX(app.pill.frame)) <= 1 && NSMaxY(app.pill.frame) < NSMinY(app.window.frame), "toolbar tracks centred frame");
        [prefsButton(controls, @selector(showShortcuts:), NSNotFound) performClick:nil];
        check(app.toolPopover.shown, "shortcuts popover");
        [app.toolPopover close];
        [prefsButton(controls, @selector(togglePill:), NSNotFound) performClick:nil];
        check(!app.pill.visible, "hide toolbar");
        shortcut(@"\\");
        check(app.pill.visible, "show toolbar by shortcut");
        shortcut(@"q"); return;
    }
    NSString *iconCase=[NSUserDefaults.standardUserDefaults stringForKey:@"TestIconCase"];
    NSString *focusCase=[NSUserDefaults.standardUserDefaults stringForKey:@"TestFocus"];
    if (focusCase) { focusSettingsTest([focusCase isEqual:@"chromium"]); return; }
    NSString *viewportsCase=[NSUserDefaults.standardUserDefaults stringForKey:@"TestViewports"];
    if (viewportsCase) { viewportsTest([viewportsCase isEqual:@"chromium"]); return; }
    if (iconCase) {
        if ([iconCase isEqual:@"save"]) {
            [app settings:nil];
            NSButton *neon=prefsButton(app.preferences.contentView,@selector(pickIcon:),2);
            check(neon!=nil,"Neon icon row");
            [neon performClick:nil];
            check(app.preferences.isVisible,"selection leaves settings open");
            [app.preferences close];
        }
        check([selectedIcon() isEqual:@"Neon"], "icon selection persists");
        NSBitmapImageRep *actual=[NSBitmapImageRep imageRepWithData:NSApp.applicationIconImage.TIFFRepresentation];
        NSBitmapImageRep *expected=[NSBitmapImageRep imageRepWithData:iconImage(@"Neon").TIFFRepresentation];
        NSColor *a=[[actual colorAtX:actual.pixelsWide/2 y:actual.pixelsHigh/4] colorUsingColorSpace:NSColorSpace.sRGBColorSpace];
        NSColor *b=[[expected colorAtX:expected.pixelsWide/2 y:expected.pixelsHigh/4] colorUsingColorSpace:NSColorSpace.sRGBColorSpace];
        check(a && b && fabs(a.redComponent-b.redComponent)<0.05 && fabs(a.blueComponent-b.blueComponent)<0.05,
              "running app uses selected artwork");
        if ([iconCase isEqual:@"restore"]) [NSUserDefaults.standardUserDefaults removeObjectForKey:@"appIcon"];
        shortcut(@"q"); return;
    }

    check(!(app.window.styleMask & NSWindowStyleMaskTitled),"window is borderless");
    check(NSEqualSizes(app.deck.bounds.size,app.window.frame.size),"page fills the window");
    NSRect screen = app.window.screen.visibleFrame;
    NSRect floating = NSInsetRect(screen, 63, 71);
    [app.window setFrame:floating display:YES];
    NSRect half = screen;
    half.size.width /= 2;
    for (NSInteger side = 0; side < 2; ++side) {
        half.origin.x = NSMinX(screen) + side * NSWidth(half);
        [app.window setFrame:NSInsetRect(half, 8, 8) display:YES];
        check(app.window.contentView.layer.cornerRadius==16,"inset half uses standard corners");
    }
    NSRect example = NSMakeRect(-1440, 40, 1440, 900);
    for (int i=0;i<2;i++) {
        NSRect row = NSMakeRect(-1440,40+i*450,1440,450);
        check(tiledFrame(row,example),"top and bottom halves on secondary display");
        for (int j=0;j<2;j++)
            check(tiledFrame(NSMakeRect(-1440+j*720,row.origin.y,720,450),example),"quarter tile");
    }
    [app.window setFrame:floating display:YES];
    check(app.window.contentView.layer.cornerRadius==24 && app.window.contentView.layer.masksToBounds,"rounded page clipping");
    check(app.field.currentEditor!=nil,"palette has text focus");
    checkTopGesture(NSEventTypeLeftMouseDragged, YES);
    checkTopGesture(NSEventTypeLeftMouseUp, NO);
    NSString *quitCase = [NSUserDefaults.standardUserDefaults stringForKey:@"TestQuitCase"];
    if ([quitCase isEqual:@"fullscreen"]) {
        NSNotificationCenter *center = NSNotificationCenter.defaultCenter;
        [center addObserverForName:NSWindowDidEnterFullScreenNotification object:app.window queue:nil
                        usingBlock:^(NSNotification *note) {
            check(app.window.contentView.layer.cornerRadius == 0, "full screen has square corners");
            dispatch_async(dispatch_get_main_queue(), ^{ [app.window toggleFullScreen:nil]; });
        }];
        [center addObserverForName:NSWindowDidExitFullScreenNotification object:app.window queue:nil
                        usingBlock:^(NSNotification *note) {
            dispatch_async(dispatch_get_main_queue(), ^{
                check(app.window.contentView.layer.cornerRadius == 24, "windowed rounding restored");
                shortcut(@"q");
            });
        }];
        [app.window toggleFullScreen:nil];
        return;
    }
    if ([quitCase isEqual:@"palette"]) { shortcut(@"q"); return; }
    if ([quitCase isEqual:@"last-window"]) {
        [app dismiss];
        check(brow_new(true,true),"Chromium is the only open tab");
        shortcut(@"w");
        return;
    }
    [app dismiss];
    [app applicationShouldHandleReopen:NSApp hasVisibleWindows:YES];
    check(app.field.currentEditor!=nil,"reopen focuses address palette");
    [app dismiss];
    [(WebPage *)page() loadHTMLString:@"<title>WebKit test</title><body style='background:teal'>" baseURL:nil];
    shortcut(@"t");
    check(brow_count()==2 && app.overlay,"new tab");
    [app dismiss];
    check(brow_new(true,true),"Chromium engine replacement");
    [page() navigate:@"data:text/html,<meta%20name=theme-color%20content=coral><title>Chromium%20test</title><body%20style='background:gold'><script>let%20c=new%20AudioContext;setInterval(()=>{if(c.state=='running')document.title='Chromium%20autoplay'},20)</script>"];
    NSDate *deadline=[NSDate dateWithTimeIntervalSinceNow:12];
    [NSTimer scheduledTimerWithTimeInterval:0.05 repeats:YES block:^(NSTimer *timer) {
        BOOL webkitReady=[app.pages[@(brow_id(0))].pageTitle isEqual:@"WebKit test"];
        if ((webkitReady && [page().pageTitle isEqual:@"Chromium autoplay"]) || deadline.timeIntervalSinceNow <= 0) {
            [timer invalidate]; verifySwitches();
        }
    }];
}
static void verifySwitches(void) {

    check([page().pageTitle isEqual:@"Chromium autoplay"],"Chromium rendered the document and permits autoplay with sound");
    shortcut(@"1");
    check([page().pageTitle isEqual:@"WebKit test"],"WebKit document survives switching");
    CALayer *layer=surfaceOf(page()).layer;
    BOOL reduced=NSWorkspace.sharedWorkspace.accessibilityDisplayShouldReduceMotion ||
        [NSUserDefaults.standardUserDefaults boolForKey:@"TestReduceMotion"];
    check(([layer animationForKey:@"transform"]!=nil)!=reduced,"depth respects Reduce Motion");
    check(([layer animationForKey:@"filters.depthBlur.inputRadius"]!=nil)!=reduced,"blur respects Reduce Motion");
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW,65*NSEC_PER_MSEC),dispatch_get_main_queue(),^{
        shortcut(@"2"); shortcut(@"1"); shortcut(@"2");
        dispatch_after(dispatch_time(DISPATCH_TIME_NOW,350*NSEC_PER_MSEC),dispatch_get_main_queue(),^{
            check(brow_current()==brow_id(1),"rapid reversal ends on intended tab");
            for (NSView *v in app.deck.subviews) {
                check(v.hidden==(v!=surfaceOf(page())),"settled surface visibility");
                check(!v.layer.filters.count,"settled surfaces release blur filters");
            }
            shortcut(@"l"); check(app.field.currentEditor!=nil,"Chromium palette focus");
            [app dismiss]; shortcut(@"w");
            check(brow_count()==1,"close Chromium tab");
            check(brow_new(true,false),"quit with a live Chromium tab");
            [page() focus];
            [NSTimer scheduledTimerWithTimeInterval:0.01 repeats:NO block:^(NSTimer *unused) {
                (void)unused; fprintf(stderr,"Sending Command-Q with Chromium focused\n"); shortcut(@"q");
            }];
        });
    });
}
