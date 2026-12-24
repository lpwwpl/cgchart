本版基于 testies1216.zip 原始目录结构。逐文件核对：以下 26 个修改文件在原 IESNoVtk 与 testies1216 中的修改前内容完全一致，因此移植上一版修改；其余文件保持 testies1216 原样。未额外引入 CMakeLists.txt。

# face 接口层改造

八个分析入口：点列、足迹、光线像差、MTF、视场、畸变、三阶像差、变形。MainWindow::loadFromFile 重载负责读取并构造 DataStruct.h 中的模型；CChartWidget 的 set*Chart 创建对应 QWidget 并传入模型。每个窗口独立持有模型，关闭窗口释放。原始数据与绘图派生数据分开，属性浏览器直接修改共享 PlotSettings，模型 settings 可读取当前属性。MTF 的 plotSettings 指向实际编辑对象。PlotSetting.h 保留兼容 include。

face 是 VS 虚拟筛选器，三个文件仍在 testies 根目录。保留原有 Qwt 绘图算法，不引入 raychart/VTK。IES 主文件及原有三个 IES 对话框不在本次八个分析入口改造范围。DataStruct 中保留参考文件的通用结构，当前具体输入记录沿用原工程字段，尚未全部转换为 chart/chartLine/dotChart。PlotSettings 内仍含 Qwt 渲染指针，仅窗口有效期内使用，不适合直接序列化；原始输入记录不因显示属性修改而改变。

验证：CMake 配置尝试失败，当前环境缺少 Qt5 5.12.11 开发包，未完成编译和 GUI 测试。建议在原 VS Qt 环境重新生成，逐一打开八类文件并修改属性浏览器，检查模型 settings 中相应值。畸变原算法固定 11×11，本次拒绝非 121 点输入。每个 CChartWidget 仅装载一次。


修改文件：
- AberrationWidget.cpp
- AberrationWidget.h
- DataStruct.h
- DeformationWidget.cpp
- DeformationWidget.h
- DistortionWidget.cpp
- DistortionWidget.h
- FieldViewWidget.cpp
- FieldViewWidget.h
- FootprintWidget.cpp
- FootprintWidget.h
- MTFViewWidget.cpp
- MTFViewWidget.h
- PlotBase.cpp
- PlotBase.h
- PlotSetting.h
- SpotDiagramWidget.cpp
- SpotDiagramWidget.h
- ThirdAberrationPlot.cpp
- ThirdAberrationPlot.h
- chartWidget.cpp
- chartWidget.h
- mainwindow.cpp
- mainwindow.h
- testies.vcxproj
- testies.vcxproj.filters
## Signal forwarding update
- Eight analysis widgets emit sigRefreshPlot via requestRefresh(), invoked by the new refresh toolbar action; QwtPropertyBrowser propertyChanged forwards sigConfigPlot.
- CChartWidget forwards both signals; MainWindow exposes sigChartRefreshRequested(CChartWidget*) and sigChartConfigChanged(CChartWidget*) for consumers. No solver or file reload is automatically invoked.
- Programmatic property population guards added for InitSetupUI and line/item settings. Selection-only notifications suppressed at the outer handler; other legacy callbacks may still require runtime verification.
- chartWidget.h is QtMoc in both VS project files. No Windows/Qt compilation or GUI verification performed.
- SpotDiagramPlotter uses SimplePropertyBrowser; its edit callbacks now emit propertyChanged and line width/size population is signal-blocked.
