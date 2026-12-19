; ModuleID = 'out.ll'
source_filename = "out.ll"

define i32 @main() {
entry:
  %x = alloca i32, align 4
  store i32 3, ptr %x, align 4
  %load_var = load i32, ptr %x, align 4
  %boolean = icmp ne i32 %load_var, 0
  br i1 %boolean, label %then, label %end

then:                                             ; preds = %entry
  br label %end

end:                                              ; preds = %then, %entry
  br i1 false, label %then1, label %end2

then1:                                            ; preds = %end
  br label %end2

end2:                                             ; preds = %then1, %end
  %load_var3 = load i32, ptr %x, align 4
  %sum = add i32 %load_var3, 1
  store i32 %sum, ptr %x, align 4
  %load_var4 = load i32, ptr %x, align 4
  %boolean5 = icmp ne i32 %load_var4, 0
  br i1 %boolean5, label %then6, label %end7

then6:                                            ; preds = %end2
  br label %end7

end7:                                             ; preds = %then6, %end2
  %load_var8 = load i32, ptr %x, align 4
  ret i32 %load_var8
}
