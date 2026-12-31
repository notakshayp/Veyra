#pragma once
// The pointer is the game's own mark, turned until its point leads: the red V,
// burning, its sharp end the place that is clicked. A plainer one is a splinter
// of ember. The system moves it, so it is never a frame behind the hand.
static NSCursor* emberPointer(int kind){
 NSImage* i=[NSImage imageWithSize:NSMakeSize(44,44) flipped:YES drawingHandler:^BOOL(NSRect){
  // Drawn pointing down with its tip at the origin, then swung up and to the left.
  NSAffineTransform* t=[NSAffineTransform transform];[t translateXBy:6 yBy:5];[t rotateByDegrees:kind?152:146];[t scaleBy:kind?1:.80];
  auto line=[&](std::initializer_list<NSPoint> p,bool shut=false){NSBezierPath* b=[NSBezierPath bezierPath];bool first=true;for(auto q:p){if(first)[b moveToPoint:q];else [b lineToPoint:q];first=false;}if(shut)[b closePath];b.lineCapStyle=NSLineCapStyleButt;b.lineJoinStyle=NSLineJoinStyleMiter;b.miterLimit=20;[b transformUsingAffineTransform:t];return b;};
  auto ink=[](float r,float g,float b,float a){return [NSColor colorWithSRGBRed:r green:g blue:b alpha:a];};
  auto lit=[&](float blur,float a){NSShadow* s=[NSShadow new];s.shadowColor=ink(1,.13f,.04f,a);s.shadowBlurRadius=blur;s.shadowOffset=NSZeroSize;[s set];};
  if(kind){ // the splinter
   NSBezierPath* body=line({{0,0},{9.4,-24},{-9.4,-24}},true);[NSGraphicsContext saveGraphicsState];lit(7,1);[ink(.09f,.02f,.02f,1) setFill];[body fill];[NSGraphicsContext restoreGraphicsState];
   [[[NSGradient alloc]initWithStartingColor:ink(1,.62f,.30f,1) endingColor:ink(.62f,.05f,.02f,1)] drawInBezierPath:body angle:52];[ink(.07f,.015f,.015f,1) setStroke];body.lineWidth=1.1;[body stroke];
   NSBezierPath* hot=line({{0,-9.5},{4.1,-20.2},{-4.1,-20.2}},true);[ink(.10f,.01f,.01f,1) setFill];[hot fill];[ink(1,.86f,.66f,1) setStroke];hot.lineWidth=.9;[hot stroke];return YES;}
  // The V: two horns that taper outwards, the bar between them, the short cut under it.
  NSBezierPath* horns=line({{0,0},{6.6,-15.2},{15.2,-29.5},{9.0,-15.0},{1.2,-4.2+1.0},{0,-6.8},{-1.2,-3.2},{-9.0,-15.0},{-15.2,-29.5},{-6.6,-15.2}},true);
  horns=line({{0,1},{9.2,-15.6},{15.6,-30},{5.9,-16.4},{0,-7.4},{-5.9,-16.4},{-15.6,-30},{-9.2,-15.6}},true);
  NSBezierPath* bar=line({{-7.4,-16.0},{7.4,-16.0}});bar.lineWidth=2.5;NSBezierPath* cut=line({{0,-16.0},{0,-10.4}});cut.lineWidth=2.1;
  [NSGraphicsContext saveGraphicsState];lit(8,1);[ink(.10f,.01f,.01f,1) setStroke];[ink(.10f,.01f,.01f,1) setFill];horns.lineWidth=2.6;[horns stroke];[horns fill];bar.lineWidth=5;[bar stroke];cut.lineWidth=4.4;[cut stroke];[NSGraphicsContext restoreGraphicsState];
  [NSGraphicsContext saveGraphicsState];lit(3,.9f);[ink(1,.17f,.07f,1) setFill];[ink(1,.17f,.07f,1) setStroke];[horns fill];bar.lineWidth=2.5;[bar stroke];cut.lineWidth=2.1;[cut stroke];[NSGraphicsContext restoreGraphicsState];
  NSBezierPath* core=line({{-14.2,-27.6},{-7.6,-16.0},{0,-2.6},{7.6,-16.0},{14.2,-27.6}});core.lineWidth=1.15;[ink(1,.86f,.68f,1) setStroke];[core stroke];bar.lineWidth=.8;[bar stroke];
  return YES;}];
 return [[NSCursor alloc] initWithImage:i hotSpot:NSMakePoint(6,5)];
}
static NSCursor* stonePointer(){static NSCursor* made=nil;if(!made)made=emberPointer(0);return made;}
