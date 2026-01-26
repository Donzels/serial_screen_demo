------------------------------------
-- 提示
-- 如果使用其他Lua编辑工具编辑此文档，请将VisualTFT软件中打开的此文件编辑器视图关闭，
-- 因为VisualTFT具有自动保存功能，其他软件修改时不能同步到VisualTFT编辑视图，
-- VisualTFT定时保存时，其他软件修改的内容将被恢复。
--
-- Attention
-- If you use other Lua Editor to edit this file, please close the file editor view 
-- opened in the VisualTFT, Because VisualTFT has an automatic save function, 
-- other Lua Editor cannot be synchronized to the VisualTFT edit view when it is modified.
-- When VisualTFT saves regularly, the content modified by other Lua Editor will be restored.
------------------------------------

--下面列出了常用的回调函数
--更多功能请阅读<<LUA脚本API.pdf>>


--初始化函数
function on_init()
	set_visiable(2,5,0)--code error invisable
	display_time = 60 * get_text(1,21)	
	code_time = 0	
 	code_flag = 1	 		
	cur_screen = 0		
	set_visiable(0,43,1)-- press enable		
	set_visiable(1,43,1)
	set_visiable(3,43,1)
	set_visiable(4,43,1)
	set_visiable(5,43,1)	
	set_visiable(6,43,1)
	set_visiable(7,43,1)
	set_visiable(8,43,1)	
 -- ctrl auto
	if 1 == get_value(0,34) then--pressure
		set_enable(8,40,0)
		set_enable(8,38,0)	
	else
		set_enable(8,40,1)
		set_enable(8,38,1)	
	end
	if 1 == get_value(0,29) then--temperature
		set_enable(8,4,0)
		set_enable(8,2,0)	
	else
		set_enable(8,4,1)
		set_enable(8,2,1)	
	end		

end

--定时回调函数，系统每隔1秒钟自动调用。
function on_systick()
	-- ctrl auto
	if 1 == get_value(0,34) then--pressure
		set_enable(8,40,0)
		set_enable(8,38,0)	
	else
		set_enable(8,40,1)
		set_enable(8,38,1)	
	end
	if 1 == get_value(0,29) then--temperature
		set_enable(8,4,0)
		set_enable(8,2,0)	
	else
		set_enable(8,4,1)
		set_enable(8,2,1)	
	end	
	
	
	--time 
	code_time = code_time - 1
	print("code_time=",code_time)	
	print("cur_screen=",cur_screen)	

	if 	(code_time <= 0) then--next press pop up code
		code_flag = 1
		
 		code_time = 0	
 		
	else
		code_flag = 0	
	end

	display_time = display_time - 1
	print("display_time=",display_time)	
	if 	(display_time <= 0) then--turn off screen
		set_backlight(0)
 		display_time = 0	
	end	

	if(display_time <= 0 or code_time <= 0) then
		set_visiable(0,43,1)-- press enable		
 		set_visiable(1,43,1)
		set_visiable(3,43,1)
		set_visiable(4,43,1)
		set_visiable(5,43,1)	
		set_visiable(6,43,1)
		set_visiable(7,43,1)
		set_visiable(8,43,1)	
	end


	set_history_graph_value(3,3,get_text(0,2))--temperature
	set_history_graph_value(4,3,get_text(0,1))--humidity	
	set_history_graph_value(5,3,get_text(0,3))--pressure	
	set_history_graph_value(6,3,get_text(0,7))--accrleration	

end

--定时器超时回调函数，当设置的定时器超时时，执行此回调函数，timer_id为对应的定时器ID
function on_timer(timer_id)

end

--用户通过触摸修改控件后，执行此回调函数。
--点击按钮控件，修改文本控件、修改滑动条都会触发此事件。
function on_control_notify(screen,control,value)
	set_backlight(100)
	display_time = 60 * get_text(1,21)
	if control == 43 then
		set_visiable(0,43,0)-- press disable	
		set_visiable(1,43,0)
		set_visiable(3,43,0)
		set_visiable(4,43,0)
		set_visiable(5,43,0)	
		set_visiable(6,43,0)
		set_visiable(7,43,0)
		set_visiable(8,43,0)	
	end
	if code_flag == 1 and screen ~= 2 then
		--change_screen(2)
 		change_child_screen (2)	
	end	
	--if (screen ==8 and control == 40) or (screen ==8 and control == 38) then--ctrl pressure
		--if 1==get_value(0,34) then
			--set_value(screen, control, 1-get_value(screen,control))
		--end
	--end		
	--if (screen ==8 and control == 4) or (screen ==8 and control == 2) then--ctrl temperature
		--if 1==get_value(0,29) then
			--set_value(screen, control, 1-get_value(screen,control))
		--end
	--end			
	if screen ==2 and control == 1 and value == 1 then-- code
		if get_text(2,2) == "1" then--code
			set_text(2,2,"")
 			set_visiable(2,5,0)	
 			code_time = 60 * get_text(1,24)	
			code_flag = 0
 			set_visiable(0,43,0)-- press disable	
			set_visiable(1,43,0)
			set_visiable(3,43,0)
			set_visiable(4,43,0)
			set_visiable(5,43,0)	
			set_visiable(6,43,0)
			set_visiable(7,43,0)
			set_visiable(8,43,0)	
				
			change_screen(cur_screen)--to setting window
		else
			set_text(2,2,"")
			set_visiable(2,5,1)-- code error display
		end
	end	
	
	if screen ==2 and control == 6 and value == 1 then-- code return
		set_text(2,2,"")
		--set_visiable(2,5,1)-- code error display
		change_screen(cur_screen)
	end				

	if screen ==1 and control == 24 then -- code time	
		code_time = 60 * get_text(1,24)
	end		

end

--当画面切换时，执行此回调函数，screen为目标画面。
function on_screen_change(screen)
	set_backlight(100)
	display_time = 60 * get_text(1,21)

	if screen ~= 2 then
		cur_screen = screen
	end

	if screen ==2 then-- code input
			set_text(2,2,"")
 			set_visiable(2,5,0)	
	end		
	
end