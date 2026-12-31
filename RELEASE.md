# 发布说明（CHANGELOG）

> **版本递增规则（自 V1.0.0 起长期生效，文件头固化）**
>
> - 版本号格式 `V<major>.<minor>.<patch>`：
>   - **功能新增 / 功能变更** → 第二位 `<minor>` 递增（patch 归零）；
>   - **问题修复 / 功能完善** → 第三位 `<patch>` 递增；
>   - 破坏性契约变更（退出码语义、Manifest Schema 不兼容改动）→ 第一位 `<major>` 递增，需单独评审。
> - 每次迭代在本文件**顶部新增**一个版本条目，**永不删除历史条目**；
> - **强制要求**：无论功能开发还是问题修复，每次变更都必须新增版本条目；无特殊说明时，
>   功能新增/变更默认第二位递增、问题修复/功能完善默认第三位递增；
> - 条目分类标记：`新增` / `变更` / `修复` / `完善` / `已知限制`。

---

## V1.1.17 — 2026-12-31（插件模板指纹读文件改用 FFileHelper::LoadFileToArray，修复文件摘要恒为空哈希）

### 修复

- **`TemplateHashGuard.cpp`**：诊断跟踪显示引擎侧每个文件的 SHA-256 恒为 `e3b0c442...`
  （空输入摘要），根因是 `FileSha256` 手动 `IFileHandle::Read` 在 Commandlet 环境下读不到字节；
  改用 `FFileHelper::LoadFileToArray` 整文件读取后再计算摘要，并在 `TPL_HASH_TRACE`
  中追加每个文件的 `bytes=<读取字节数>` 便于核对。

---

## V1.1.16 — 2026-12-31（模板指纹 C++ 侧去根前缀归一化 + 逐文件诊断跟踪；修正 §6 插件 DLL 路径）

### 修复

- **`TemplateHashGuard.cpp` / `TemplateHashGuard.h`**：目录指纹的相对路径计算改为显式剥根前缀
  （`ConvertRelativePathToFull` + 统一正斜杠 + 大小写不敏感前缀判定），不再依赖 UE 4.26 上
  `FPaths::MakePathRelativeTo(Rel, *(Root / TEXT("")))` 的隐含截断行为（该调用与 Python 侧
  `relative_to().as_posix()` 结果不一致时会导致 `TPL_HASH_MISMATCH` 误报退出码 3）；
- **`CarlaAssetImportCommandlet.cpp` / `TemplateHashGuard`**：新增逐文件诊断跟踪
  `GetLastDigestTrace()`（目录、文件数、每个文件的相对路径与 SHA-256、最终 actual 值），
  指纹不匹配时以 `TPL_HASH_TRACE` INFO 条目写入引擎 JSON 报告，便于与 Python 侧逐项比对；
- **`docs/DEPLOYMENT.md`**：§6 目录与权限表中插件 DLL 路径修正为
  `$CARLA_SRC/Unreal/CarlaUE4/Plugins/CarlaAssetImporter/Binaries/Win64/`（与步骤 7 验证路径一致）。

---

## V1.1.15 — 2026-12-31（插件首次编译通过；修正文档中插件 DLL 验证路径）

### 修复

- 插件在 UE 4.26 上首次完整编译通过（生成 `UE4Editor-CarlaAssetImporter.dll`）；
- **`docs/DEPLOYMENT.md`**：插件产物验证路径修正为
  `Plugins/CarlaAssetImporter/Binaries/Win64/UE4Editor-CarlaAssetImporter.dll`
  （UE 插件二进制输出在插件目录内，不在工程 `Binaries/Win64`）。

---

## V1.1.14 — 2026-12-31（插件编译第九轮修复：质量覆盖改用 SetMassOverride）

### 修复

- **`VehiclePhysicsBuilder.cpp`**：`MassInKgOverride` 为 protected 成员，改用公开接口
  `FBodyInstance::SetMassOverride(MassKg, true)` 设置质量覆盖。

---

## V1.1.13 — 2026-12-31（插件编译第八轮修复：FKSphereElem、BodyInstance 反射获取）

### 修复

- **`VehiclePhysicsBuilder.cpp`**：`FSphereElem` → `FKSphereElem`；移除 `FKConvexElem::ElemScale`；
  通过反射（`BodyInstance`/`DefaultInstance` 结构属性）获取 `FBodyInstance*` 后设置碰撞配置、
  模拟开关与质量覆盖（4.26 中 `UBodySetup`/`USkeletalBodySetup` 无直接 `BodyInstance` 成员）。

---

## V1.1.12 — 2026-12-31（插件编译第七轮修复：FScriptArrayHelper::AddValues 签名、移除 SkeletalBodySetup.h）

### 修复

- **`VehicleFactoryRegistrar.cpp`**：`FScriptArrayHelper::AddValues(1)` 单参调用（4.26 无 bool 参数）；
- **`VehiclePhysicsBuilder.cpp`**：移除不存在的 `PhysicsEngine/SkeletalBodySetup.h`
  （`USkeletalBodySetup` 声明在 `PhysicsEngine/BodySetup.h` 中，已包含）。

---

## V1.1.11 — 2026-12-31（插件编译第六轮修复：保存接口改用 FEditorFileUtils::SaveDirtyPackages）

### 修复

- **`MapImporter.cpp` / `VehicleFactoryRegistrar.cpp`**：移除不存在的
  `EditorLoadingAndSavingUtils.h` 与 `UEditorLoadingAndSavingUtils::SavePackages`，
  改用已验证可编译的 `FEditorFileUtils::SaveDirtyPackages(false, bMap, true, true, false)`。

---

## V1.1.10 — 2026-12-31（插件编译第五轮修复：物理资产/地图导入/工厂注册 UE 4.26 API）

### 修复

- **`VehiclePhysicsBuilder.cpp`**（按 UE 4.26 物理资产模型重写）：`USkeletalBodySetup`
  + `Phys->SkeletalBodySetups.Add(...)`（去掉不存在的 `AddBodySetup`/`FPhysicalBonePair`/
  `AnalysisFilter`/`PhysicalAnimationData`）；`FKConvexElem`/`FSphereElem` 值类型
  （去掉不存在的 `UConvexElem`/`USphereElem`）；`Mesh->Skeleton`/`Mesh->RefSkeleton`；
  `MarkPendingKill()` 替代 `MarkAsGarbage()`；车轮骨骼数组改为指针数组；`bGenerateHitEvents`
  以反射写入；
- **`MapImporter.cpp`**：`GetStaticMaterials()` → `StaticMaterials`；物理就绪检查改为
  `IsCollisionEnabled() && !BodyInstance.IsValidBodyInstance()`；`NavSys->Build()` 按 void
  处理；`FEditorFileUtils::SavePackages` → `UEditorLoadingAndSavingUtils::SavePackages`；
- **`VehicleBlueprintAssembler.cpp`**：`TryResolveClass()` → `Cast<UClass>(TryLoad())`；
  `GetSkeleton()` → `Skeleton`；
- **`VehicleFactoryRegistrar.cpp`**：`FScriptArrayHelper::AddZeroed/GetPtr` →
  `AddValues(1, true)` / `GetRawPtr` + `reinterpret_cast`；`SavePackages` 同步替换。

---

## V1.1.9 — 2026-12-31（插件编译第四轮修复：移除 StreamableManager 头依赖）

### 修复

- **`MapImporter.cpp`**：移除对 `StreamableManager.h` 的包含与 `FStreamableManager`
  调用（UE 4.26 头路径不确定），`WaitForSceneReady` 改为直接调用
  `ProcessAsyncLoading(false, false, 0.f)` 泵送异步加载 + 轮询物理 Body 就绪，
  补 `HAL/PlatformProcess.h` 头文件。

---

## V1.1.8 — 2026-12-31（插件编译第三轮修复：资产数据/软引用属性/头文件路径）

### 修复

- **`GoldenTemplateCopier.cpp`**：`FAssetData::GetName()` → `AssetName`；
  `FSoftObjectPath::TryResolveObject()` → `TryLoad()`；软引用属性改写改为按 UE 4.26
  存储布局操作 `FSoftObjectPtr`（去掉不存在的 `GetSoftObjectPath/Set/Clone`）；
- **`VehicleBlueprintAssembler.cpp`**：软对象/软类属性写入改为 `FSoftObjectPtr` 存储赋值；
  数值/布尔属性改用 `SetPropertyValue`；
- **`VehicleFactoryRegistrar.cpp`**：`FStrProperty`/`FIntProperty` 改用 `SetPropertyValue`；
- **`MapImporter.cpp`**：`Engine/EngineUtils.h` → `EngineUtils.h`；
  `Streaming/StreamableManager.h` → `StreamableManager.h`。

---

## V1.1.7 — 2026-12-31（插件编译第二轮修复：generated.h 位置、类名、FBX 导入 API）

### 修复

- **`AssetManifest.h`**：`#include "AssetManifest.generated.h"` 移至 USTRUCT 声明之前
  （放末尾时 `GENERATED_BODY()` 宏展开时尚未定义，C4430 依旧报错）；
- **`CarlaAssetImportCommandlet.cpp`**：移除 UE 4.26 不存在的
  `FCoreUObjectDelegates::PostGarbageCollect` 广播；修正类名 `UVehicleFactoryRegistrar`
  → `UCarlaVehicleFactoryRegistrar`、`FCarlaMapImporter` → `UCarlaMapImporter`；
- **`CarlaFbxImporter.cpp`**：移除 `UFbxImportUI::bAutomatedImportShouldResetToDefaultSettings`；
  `ImportObject` 第 7 参改为 `bool&` 局部变量；`USkeletalMesh::GetSkeleton/SetSkeleton`
  改为直接访问 `Skeleton` 成员。

---

## V1.1.6 — 2026-12-31（插件 C++ 首次真实编译错误修复：UHT/JSON/C++14/头文件冲突）

### 修复

- **`AssetManifest.h`**：补齐 `#include "AssetManifest.generated.h"`，修复
  `GENERATED_BODY()` 未定义导致的 C4430 / `StaticStruct` 缺失；
- **`AssetManifest.cpp`**：改用 `Misc/FileHelper.h`；`ReadJsonFile` 输出改为
  `TSharedPtr<FJsonObject>` 并修正 `FJsonSerializer::Deserialize` 调用；移除 C++17
  if-init 语法（UE 4.26 默认 C++14）改为 C++14 写法；数值/颜色显式窄化转换；
- **FBX 导入器文件改名**：`FbxImporter.h/.cpp` → `CarlaFbxImporter.h/.cpp`，避免与引擎
  `UnrealEd/Public/FbxImporter.h`（含 `fbxsdk.h`）冲突；`UFbxFactory::ImportObject`
  改为 7 参标准签名；Build.cs 增加 `AssetRegistry` 模块依赖；
- **`MapImporter.cpp`**：补齐 `Editor.h`/`EngineUtils.h`/`AssetManager.h`/`UnrealType.h`
  等头文件，`UWorldSettings` 修正为 `AWorldSettings`；
- **`VehicleBlueprintAssembler.cpp` / `VehicleFactoryRegistrar.cpp`**：移除 C++17
  if-init；`CompileBlueprint` 改为按 `BP->Status == BS_Error` 判失败；
  `VehiclePhysicsBuilder.cpp` 改用 `FReferenceSkeleton::FindBoneIndex`；
  `GoldenTemplateCopier.cpp` 关闭保存弹窗（`bPromptUserToSave=false`）。

---

## V1.1.5 — 2026-12-31（插件 Build.cs 移除 FBXImporter 模块依赖并修正 FBX 头文件）

### 修复

- **`CarlaAssetImporter.Build.cs`**：从 `PrivateDependencyModuleNames` 移除不存在的
  `FBXImporter` 模块，修复 `Could not find definition for module 'FBXImporter'` 导致
  UBT 无法生成 makefile、插件无法编译的问题；
- **`FbxImporter.cpp`**：头文件改为 UE 4.26 内置 `UnrealEd` 模块路径
  `Factories/FbxFactory.h`、`Factories/FbxImportUI.h`；插件 `VersionName` 升至 1.0.2；
  同步更新 `DEPLOYMENT.md` 插件编译验证清单条目。

---

## V1.1.4 — 2026-12-31（插件 `.uplugin` 移除不存在的 FBXImporter 依赖）

### 修复

- **`plugin/CarlaAssetImporter/CarlaAssetImporter.uplugin`**：移除 `Plugins` 段对
  `FBXImporter` 插件的依赖（UE 4.26 无该插件，`UFbxFactory` 属于内置 `UnrealEd` 模块），
  修复生成工程时 `Unable to find plugin 'FBXImporter'` 告警及插件无法被工程识别的问题；
  插件 `VersionName` 升至 1.0.1；同步修正 `DEPLOYMENT.md` 插件编译验证清单对应条目。

---

## V1.1.3 — 2026-12-31（部署手册 UBT 路径与引擎验证修正）

### 修复

- **`docs/DEPLOYMENT.md` §2 步骤 5.3/5.5**：UE 4.26 的 UnrealBuildTool 路径并非固定
  `Engine/Binaries/DotNET/UnrealBuildTool/UnrealBuildTool.exe`（4.26 通常为
  `Engine/Binaries/DotNET/UnrealBuildTool.exe`），改为用 `Get-ChildItem` 定位实际路径；
  补充 `UE4Editor.exe` / `UE4Editor-Cmd.exe` 产物核对与 `Target is up to date` 判定说明。

---

## V1.1.2 — 2026-12-31（部署手册命令可直接复制执行）

### 修复

- **`docs/DEPLOYMENT.md` 路径占位符**：§0.3 改为在 PowerShell 会话中一次性定义
  `$REPO` / `$UE_ROOT` / `$CARLA_SRC` / `$CARLA_RELEASE` / `$BLENDER` 变量，全文命令与
  验收表统一改用变量，避免复制 `<CARLA_SRC>` 等占位符导致「路径中具有非法字符」错误；
  补充 PowerShell 中路径不能单独当命令执行的说明；§2 步骤 6 黄金模板校验资产名改为
  实际生成的 `BP_Template` / `Template_FrontWheel_L/_R` / `Template_RearWheel_L/_R`
  （含 `AnimBP_Template` 说明）；验收清单版本号同步。

---

## V1.1.1 — 2026-12-30（黄金模板脚本车轮命名兼容修复）

### 修复

- **`tools/make_golden_template.py` 车轮蓝图识别**：兼容 CARLA 官方车型的车轮命名
  （`BP_<车型>_FLW / FRW / RLW / RRW`），不再把四个车轮蓝图误判为 `BP_*` 主蓝图导致
  `BP_Template` 命名冲突；左/右车轮分别映射为 `Template_FrontWheel_L/_R`、
  `Template_RearWheel_L/_R`（全称 `*FrontWheel*` / `*RearWheel*` 仍映射为
  `Template_FrontWheel` / `Template_RearWheel`），同步更新脚本文档与 `DEPLOYMENT.md` 说明。

---

## V1.1.0 — 2026-12-30（黄金模板生成工具 + 系统化部署手册）

### 新增

- **黄金模板生成脚本** `tools/make_golden_template.py`：从官方车型目录（默认 `Tesla` /
  `vehicle.tesla.model3`）复制整套资产到 `Content/Carla/Blueprints/Vehicles/_Template/`，
  并按插件识别规则成对重命名 `.uasset/.uexp`（`BP_*`→`BP_Template`、
  `*AnimBP*`→`AnimBP_Template`、`*FrontWheel*`→`Template_FrontWheel`、
  `*RearWheel*`→`Template_RearWheel`）；支持 `--dry-run` 预览、`--force` 重建、
  `--vehicles-dir` 显式指定，缺省从 `configs/settings.json` 的 `golden_template_dir`
  推导；完成后调用 `carla_asset.checksum.template_checksum` 打印目录指纹供写入 Manifest。

### 修复

- **`requirements.txt` 编码**：增加 UTF-8 BOM，修复 Windows 中文环境下
  `pip install -r requirements.txt` 按 GBK(cp936) 解码含中文注释的 UTF-8 文件报
  `UnicodeDecodeError: 'gbk' codec can't decode byte 0xa1` 的安装失败。

### 完善

- **`docs/DEPLOYMENT.md` 重写为系统化部署手册**：部署总览（角色矩阵/拓扑/路径约定）、
  通用前提与版本矩阵、构建端 9 步部署（Python 工具链、Blender、VS2019 组件、
  UE 4.26 源码引擎含 `Missing ...UnrealBuildTool.exe after build` 排查、CARLA 源码工程、
  插件安装编译验证、黄金模板指纹、Release CARLA + `settings.json` + `doctor` 验收）、
  运行端（Windows/Linux）、CI Agent、端到端作业命令表、目录与权限、升级与回滚、
  17 项部署验收清单、部署期故障速查。
- 同步更新 `USER_MANUAL.md` / `TROUBLESHOOTING.md` / `INJECT_RELEASE.md` 中指向
  DEPLOYMENT 的章节引用（模板指纹计算 → §2 步骤 8；手工回滚 → §7.2）。
- 版本号同步至 V1.1.0（`pyproject.toml` / `carla_asset/__init__.py` / `gui/__init__.py` /
  README / 文档头）。

---

## V1.0.1 — 2026-11-07（代码审查整改）

依据《详细设计文档 V1.4》对全部代码完成专项审查（功能符合性 / 内存与边界异常 /
并发与性能），本节为整改清单。全部整改附带新增回归用例，pytest 77 项全部通过。

### 修复

- **inject 幂等与回滚全通路闭环**（设计目标 5/§4.5）：
  - pak 通路指纹由 `(文件名, "pak")` 占位修正为 **文件内容 SHA-256**，并前置幂等检查
    （重复注入相同 pak 直接跳过，`--force` 可强制重注；包内容变更能被感知）；
    记录与比对严格同源同算法，消除既往“指纹记录与比对不一致”同类缺陷；
  - Linux ImportAssets.sh 通路补齐 **注入前快照备份 + 失败真回滚 + 成功后指纹记录**
    （此前传 `None` 仅输出“无需回滚”误导信息，且从不记录指纹）；
  - 逐文件指纹改为 **流式哈希**（复用 `checksum.file_sha256`，pack 侧同步），
    消除大体积 .uasset 整文件读入内存的 OOM 风险。
- **zip 解包路径穿越防护**：`read_package` 对 zip 条目增加与 tar.gz 同款的绝对路径/`..`
    预检，恶意或损坏包不再能写出目标目录之外（报 `PKG_CORRUPT`，退出码 1）。
- **smoke JUnit XML 真实落地**：`write_junit` 此前无任何调用点（V1.0.0 文档声称失实），
    现每次冒烟自动产出 `reports/smoke.junit.xml` 并计入 artifacts；属性值全部 XML
    转义，含引号/尖括号的诊断详情不再破坏 XML 合法性。
- **smoke 参数透传**：地图冒烟 TrafficManager 探测改用 CLI 传入的 `--host/--port`，
    非默认端口下 check03 不再必失败；探测 Client 补齐 10s 超时。
- **validate 退出码一致性**：Blender 侧报告解析失败但退出码为 1 时，兜底补录 ERROR
    并附 stderr 尾部，保证“存在 ERROR → 退出码 1”契约不留缺口。
- **配置损坏可读化**：`settings.json` JSON 语法错误新增 `SettingsError`，CLI 映射为
    退出码 3（`ENV_SETTINGS_INVALID`）并附修复指引，不再落入意外异常兜底报 2。
- **Ctrl+C 语义修正**：KeyboardInterrupt 退出码由 2（引擎内部错误）改为 130（128+SIGINT 惯例）。
- **Blender 校验边界**（validate_mesh.py）：空包围盒集、`wheels∉{2,4}`（单独调用时）
    直接 ERROR 阻断，修复两轮车骨骼子集切片表达式 `[:declared-2+2]` 恒为全集的写法；
    删除退化面检测中的死代码分支。
- **冒烟资源回收**：车辆 check07 的 Lidar 传感器与 QueueSensor 登记统一由 `cleanup()`
    销毁（异常路径不泄漏）；地图 check03 测试车辆 try/finally 销毁；check04 不再误销毁
    环境已有行人，只销毁本次生成个体。

### 完善

- **GUI 注入二次确认改为真实差异清单**：新增 `gui/preview.py`（只读复用 CLI 核心函数
    解包比对，不写目标、不破薄壳契约），预览不可用时明示原因，不再展示占位假数据。
- **ImportAssets.sh 异常精细处理**：bash 缺失/启动失败 → 退出码 3（`ENV_BASH_MISSING`，
    提示 Windows 运行机改用 zip 通路）；超时 → 退出码 2（`IMPORT_SH_TIMEOUT`）并回滚。
- **窗口标题与版本号单一来源**：GUI 标题改读包版本（`gui.__version__`）。

### 修复（UE 4.26 C++ 插件，需重新编译，见 DEPLOYMENT）

- `TemplateHashGuard`：模板目录相对路径排序改为大小写敏感码点序（`FString::Sort` 默认
  IgnoreCase），与 Python `checksum.py` 严格对齐，消除混合大小写文件名下哈希卡点误报
  退出码 3 的风险；
- `CarlaAssetImportCommandlet`：引擎侧 JSON 报告 `exit_code` 写入真实返回码 0/1/2/3
  （此前恒为 HasErrors 推断的 0/1，GUI/CI 会把环境错误误读为校验失败）；
- `MapImporter::WaitForSceneReady`：等待循环内显式 `ProcessAsyncLoading(true)` 泵送异步
  加载管线（此前纯 Sleep 轮询无法推进加载，可能恒定超时退出码 2）；物理就绪检查由全局
  `TObjectIterator` 收窄为 `FActorIterator` 限目标世界，消除大场景轮询性能开销；
- `VehiclePhysicsBuilder`：骨骼索引 `INDEX_NONE`（车身/车轮骨骼未命中）时报错失败而非
  静默生成未绑定碰撞体；失败路径 `MarkAsGarbage()` 释放 `RF_Standalone` 临时资产，
  避免进程内常驻。

### 已知限制（本次审查发现，需 UE 实机验证后排期，未在本版修改）

- 地图管线缺关卡加载/保存环节：`MapImporter` 全程使用当前编辑器默认世界，地形
  StaticMesh 所在包未显式保存（`LoadedWorld` 成员声明后未使用）；
- `FbxImporter::ImportStaticMesh` 忽略 `bSimpleCollision` 参数，简模轨“自动简单碰撞/降精度”
  未实际落地；
- `GoldenTemplateCopier::SaveGeneratedAssets` 依赖全局 SaveDirtyPackages 而非显式保存
  收集到的包列表，弱指针追踪与注释不符（插入 GC 时可能静默漏存）；
- `FlushPendingRegistrations` 假设批内同一 VehicleFactory，多工厂混合批次仅编译首个；
  `-batch-size` 分片 GC 在“单进程单资产”架构下仅对 BatchSize=1 生效；
- C 轨“人工审核卡点”仅为流程约定（文档/报错指引），工具侧无强制拦截。

---

## V1.0.0 — 2026-11-07（首个正式版本）

依据《CARLA 车辆与地图资产自动化导入工具系统详细设计文档 V1.4》完成全量功能交付。

### 新增

- **CLI 工具链 `carla-asset`（唯一业务逻辑载体）**，七个子命令 + `doctor` 环境自检：
  - `validate`：Blender 后台 L1 前置资产合规校验（错误左移）；
  - `rig`：自动绑骨到 CARLA 标准五骨骨架并导出合规 FBX（检查 → 修复 → 回读验证三段式，支持 `--mirror-y`）；
  - `build-vehicle` / `build-map`：拉起 UE4Editor-Cmd 执行 `CarlaAssetImport` Commandlet，
    支持 `--dry-run` / `--skip-factory` / `--skip-navmesh` / `--batch-size`；
  - `pack`：平台差异化打包（win→zip、linux→tar.gz、可选 pak 委托 UnrealPak），Manifest 随包归档；
  - `inject`：Release 版幂等注入（目录结构自动探测、指纹跳过、快照备份、`--rollback-on-fail` 自动回滚）；
  - `smoke`：注入后冒烟回归（车辆八项 / 地图六项，`--batch` 批量模式，产出 JUnit XML）。
- **统一退出码契约**：`0` SUCCESS / `1` ASSET_VALIDATION_FAIL / `2` ENGINE_INTERNAL_ERROR /
  `3` ENVIRONMENT_ERROR；统一 JSON 诊断报告模型（level/code/message/suggestion/file/line），
  全部子命令支持 `--report`。
- **UE 4.26 C++ 插件 `CarlaAssetImporter`**（源码交付，目标机编译）：
  - `CarlaAssetImportCommandlet`：vehicle/map 双模式编排，批末统一 GC 与事务 Flush；
  - `TemplateHashGuard`：★黄金模板 SHA-256 绝对卡点（内嵌 FIPS 180-4 实现，与 Python 端 `checksum.py` 同算法）；
  - `FbxImporter`：固化导入参数（单位 cm、+X Forward、-Z 转换、不导入叶骨骼）；
  - `GoldenTemplateCopier`：`IAssetTools::Duplicate` 复制模板 + 引用改写 Visitor；
  - `VehiclePhysicsBuilder`：清默认胶囊 → 车身 SingleConvexHull → 车轮 Sphere/Kinematic/HitEvents → 约束断言；
  - `VehicleBlueprintAssembler`：映射表改写（SkelMesh/PhysicsAsset/AnimBP/前后轮 BP/VehicleBP），父类强制 `BaseVehiclePawn`；
  - `VehicleFactoryRegistrar`：★通道 A 双注册 + CDO Vehicles 数组幂等追加 + 延迟编译事务队列（批末统一
    `CompileBlueprint + MarkDirty + Save`）；`--skip-factory` 走通道 B 降级按路径加载；
  - `MapImporter`：FBX 导入 → XODR 路网绑定 → 材质适配（可关）→ ★NavMesh 两阶段生成
    （FStreamableManager 异步等待碰撞与 Actor 就绪后先车辆层后行人层 Rebuild）→ 关卡清单注册。
- **Blender 脚本**：`validate_mesh.py`（单位/轴向/车轮分件/骨架/原点接地/非等比缩放 ERROR 级，
  车轮盘状度+体积占比聚类识别与象限排序，地图 FBX↔XODR 一致性）、`rig_and_validate.py`（刚性权重 1.0，
  禁包络/平滑，导出参数固化）。
- **PyQt5 GUI 薄壳 `carla-asset-gui`**：步骤导航树（绿/红状态）+ 流式日志关键字高亮 + 诊断卡片
  （点击跳转关联文件）+ 启动环境自检禁用缺失步骤 + 注入/覆盖/回滚前差异清单二次确认；
  仅通过 subprocess 调 CLI 并解析 JSON 报告，零业务逻辑。
- **Manifest 契约层**：`schemas/vehicle.schema.json` / `map.schema.json` 强校验、
  make/model 强制小写归一化、交叉一致性（蓝图父类红线、wheels∈{2,4}、XODR/FBX 同名）；
  示例清单 `manifests/vehicles/su7.json`、`manifests/maps/town10.json`。
- **CI 流水线** `ci/pipeline.yml`：四 Stage（Lint & Validate → Build Host Commandlet →
  Package → Inject + Smoke），产物与 JUnit 报告归档。
- **单元测试** `tests/`：Schema、小写归一化、模板哈希（含文档示例向量）、退出码映射、
  pack/inject 正斜杠归一、注入幂等与快照回滚（tmp_path 模拟）、报告序列化、车轮象限排序纯算法、
  CLI 参数契约。
- **跨平台路径归一化**：pack/inject 全程 `pathlib` + `as_posix()`，包内清单 JSON 同样正斜杠，
  杜绝反斜杠导致的 Asset Registry 解析失败。
- **防 OOM 机制**：`--batch-size=N` 透传，Commandlet 每 N 个资产显式 `CollectGarbage`。
- **文档**：README、USER_MANUAL、DEPLOYMENT、IMPORT_SPEC、INJECT_RELEASE、TROUBLESHOOTING。

### 已知限制

- 目标 CARLA 版本锁定 0.9.16（UE 4.26），不承诺兼容其他版本；
- 六轮及以上多轴车型暂不支持（Schema 红线 `wheels ∈ {2, 4}`）；
- C++ 插件需在使用方 UE 4.26 + CARLA 源码环境编译（本仓库交付源码与编译验证清单，见 DEPLOYMENT.md）；
- 通道 B（`--skip-factory`）注册的车辆不支持 Blueprint Library `filter` 检索；
- pak 格式打包依赖 UnrealPak，无引擎环境时返回退出码 3。
