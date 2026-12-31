#pragma once
#if !defined(TIL_USIZE32) && !defined(TIL_USIZE64)
#define TIL_USIZE32 1
#endif
#include "ext.h"

typedef struct TilClosure TilClosure;
struct TilClosure {
    void *call;
    void *env;
    void (*drop)(void *);
    void *(*clone)(void *);
};

typedef struct Mode Mode;
typedef struct Vec__Dynamic Vec__Dynamic;
typedef struct Slice__Dynamic Slice__Dynamic;
typedef struct Str Str;
typedef struct OutOfBounds OutOfBounds;
typedef struct KeyNotFound KeyNotFound;
typedef struct Vec__Str Vec__Str;
typedef struct Slice__Str Slice__Str;
typedef struct Any Any;
typedef struct Dynamic Dynamic;
typedef struct DivideByZero DivideByZero;
typedef struct IntegerOverflow IntegerOverflow;
enum {
    Primitive_TAG_I16,
    Primitive_TAG_U16,
    Primitive_TAG_I8,
    Primitive_TAG_U8,
    Primitive_TAG_U32,
    Primitive_TAG_I32,
    Primitive_TAG_U64,
    Primitive_TAG_I64,
    Primitive_TAG_F32,
    Primitive_TAG_Bool,
    Primitive_TAG_F64
};
typedef struct Primitive Primitive;
enum {
    Type_TAG_Unknown,
    Type_TAG_None,
    Type_TAG_Struct,
    Type_TAG_StructDef,
    Type_TAG_Enum,
    Type_TAG_EnumDef,
    Type_TAG_FuncDef,
    Type_TAG_FuncPtr,
    Type_TAG_Dynamic,
    Type_TAG_Custom,
    Type_TAG_Primitive,
    Type_TAG_FuncPtrSig,
    Type_TAG_Body,
    Type_TAG_StructSym,
    Type_TAG_EnumSym,
    Type_TAG_CustomSym,
    Type_TAG_FuncPtrSigSym
};
typedef struct Type Type;
enum {
    FuncType_TAG_Func,
    FuncType_TAG_Proc,
    FuncType_TAG_Test,
    FuncType_TAG_Macro,
    FuncType_TAG_ExtFunc,
    FuncType_TAG_ExtProc,
    FuncType_TAG_LazyFunc,
    FuncType_TAG_LazyProc,
    FuncType_TAG_CoreFunc,
    FuncType_TAG_CoreProc,
    FuncType_TAG_CoreLazyFunc,
    FuncType_TAG_TestError
};
typedef struct FuncType FuncType;
enum {
    OwnType_TAG_Own,
    OwnType_TAG_Ref,
    OwnType_TAG_Shallow
};
typedef struct OwnType OwnType;
enum {
    GcStorage_TAG_Unset,
    GcStorage_TAG_Stack,
    GcStorage_TAG_HeapBox
};
typedef struct GcStorage GcStorage;
typedef struct Option__Expr Option__Expr;
typedef struct Declaration Declaration;
typedef struct FuncSig FuncSig;
typedef struct FunctionDef FunctionDef;
typedef struct FCallData FCallData;
typedef struct LiteralNumData LiteralNumData;
typedef struct IdentData IdentData;
typedef struct FieldAccessData FieldAccessData;
typedef struct StructDef StructDef;
typedef struct VariantDef VariantDef;
typedef struct EnumDef EnumDef;
typedef struct AssignData AssignData;
typedef struct FieldAssignData FieldAssignData;
typedef struct ForInData ForInData;
enum {
    Literal_TAG_Str,
    Literal_TAG_Num,
    Literal_TAG_Bool,
    Literal_TAG_Null,
    Literal_TAG_MapLit,
    Literal_TAG_SetLit
};
typedef struct Literal Literal;
typedef struct MatchData MatchData;
typedef struct CaseData CaseData;
typedef struct CaptureBlockData CaptureBlockData;
typedef struct PrecomputedSequenceData PrecomputedSequenceData;
enum {
    NodeType_TAG_Body,
    NodeType_TAG_Literal,
    NodeType_TAG_Ident,
    NodeType_TAG_Decl,
    NodeType_TAG_Assign,
    NodeType_TAG_FCall,
    NodeType_TAG_FuncDef,
    NodeType_TAG_StructDef,
    NodeType_TAG_EnumDef,
    NodeType_TAG_FieldAccess,
    NodeType_TAG_FieldAssign,
    NodeType_TAG_Return,
    NodeType_TAG_If,
    NodeType_TAG_While,
    NodeType_TAG_ForIn,
    NodeType_TAG_NamedArg,
    NodeType_TAG_Break,
    NodeType_TAG_Continue,
    NodeType_TAG_Switch,
    NodeType_TAG_Match,
    NodeType_TAG_Case,
    NodeType_TAG_NoDefaultArg,
    NodeType_TAG_Throw,
    NodeType_TAG_Catch,
    NodeType_TAG_RestPattern,
    NodeType_TAG_CaptureBlock,
    NodeType_TAG_Loc,
    NodeType_TAG_BodyValue,
    NodeType_TAG_ListPattern,
    NodeType_TAG_PrecomputedSequence
};
typedef struct NodeType NodeType;
typedef struct Expr Expr;
typedef struct Option__ref_Declaration Option__ref_Declaration;
typedef struct Option__ref_Str Option__ref_Str;
typedef struct Map__Str_USize Map__Str_USize;
typedef struct Vec__VariantDef Vec__VariantDef;
typedef struct Vec__Declaration Vec__Declaration;
typedef struct Vec__Expr Vec__Expr;
typedef struct Vec__USize Vec__USize;
typedef struct Tuple Tuple;
typedef struct KwargsMap KwargsMap;
typedef struct Map__Str_Tuple Map__Str_Tuple;
typedef struct Vec__Tuple Vec__Tuple;
typedef struct Range Range;
typedef struct FileError FileError;
typedef struct File File;
typedef struct Dir Dir;
enum {
    Option__Str_TAG_None,
    Option__Str_TAG_Some
};
typedef struct Option__Str Option__Str;
typedef struct Cmd Cmd;
enum {
    DiagnosticPhase_TAG_Unknown,
    DiagnosticPhase_TAG_Load,
    DiagnosticPhase_TAG_Lex,
    DiagnosticPhase_TAG_Parse,
    DiagnosticPhase_TAG_Type,
    DiagnosticPhase_TAG_Ownership,
    DiagnosticPhase_TAG_Runtime
};
typedef struct DiagnosticPhase DiagnosticPhase;
enum {
    DiagnosticSeverity_TAG_Error,
    DiagnosticSeverity_TAG_Note,
    DiagnosticSeverity_TAG_Help
};
typedef struct DiagnosticSeverity DiagnosticSeverity;
typedef struct SourceDiagnostic SourceDiagnostic;
enum {
    TokenType_TAG_Eof,
    TokenType_TAG_LParen,
    TokenType_TAG_RParen,
    TokenType_TAG_LBrace,
    TokenType_TAG_RBrace,
    TokenType_TAG_LBracket,
    TokenType_TAG_RBracket,
    TokenType_TAG_Comma,
    TokenType_TAG_Colon,
    TokenType_TAG_Question,
    TokenType_TAG_Bang,
    TokenType_TAG_Minus,
    TokenType_TAG_Plus,
    TokenType_TAG_Star,
    TokenType_TAG_Slash,
    TokenType_TAG_Percent,
    TokenType_TAG_Ampersand,
    TokenType_TAG_Pipe,
    TokenType_TAG_Caret,
    TokenType_TAG_Dot,
    TokenType_TAG_DotDot,
    TokenType_TAG_DotDotDot,
    TokenType_TAG_Eq,
    TokenType_TAG_EqEq,
    TokenType_TAG_Neq,
    TokenType_TAG_Lt,
    TokenType_TAG_LtEq,
    TokenType_TAG_Gt,
    TokenType_TAG_GtEq,
    TokenType_TAG_PlusPlus,
    TokenType_TAG_MinusMinus,
    TokenType_TAG_AmpAmp,
    TokenType_TAG_PipePipe,
    TokenType_TAG_ColonEq,
    TokenType_TAG_Ident,
    TokenType_TAG_StringTok,
    TokenType_TAG_Number,
    TokenType_TAG_Char,
    TokenType_TAG_DocComment,
    TokenType_TAG_KwMut,
    TokenType_TAG_KwConst,
    TokenType_TAG_KwOwn,
    TokenType_TAG_KwRef,
    TokenType_TAG_KwShallow,
    TokenType_TAG_KwStruct,
    TokenType_TAG_KwEnum,
    TokenType_TAG_KwNamespace,
    TokenType_TAG_KwInterface,
    TokenType_TAG_KwImplements,
    TokenType_TAG_KwFunc,
    TokenType_TAG_KwProc,
    TokenType_TAG_KwTest,
    TokenType_TAG_KwTestError,
    TokenType_TAG_KwMacro,
    TokenType_TAG_KwExtFunc,
    TokenType_TAG_KwExtProc,
    TokenType_TAG_KwExtStruct,
    TokenType_TAG_KwLazyFunc,
    TokenType_TAG_KwLazyProc,
    TokenType_TAG_KwCoreFunc,
    TokenType_TAG_KwCoreProc,
    TokenType_TAG_KwCoreLazyFunc,
    TokenType_TAG_KwReturns,
    TokenType_TAG_KwThrows,
    TokenType_TAG_KwIf,
    TokenType_TAG_KwElse,
    TokenType_TAG_KwWhile,
    TokenType_TAG_KwFor,
    TokenType_TAG_KwIn,
    TokenType_TAG_KwSwitch,
    TokenType_TAG_KwMatch,
    TokenType_TAG_KwCase,
    TokenType_TAG_KwDefault,
    TokenType_TAG_KwReturn,
    TokenType_TAG_KwThrow,
    TokenType_TAG_KwCatch,
    TokenType_TAG_KwBreak,
    TokenType_TAG_KwContinue,
    TokenType_TAG_KwDefer,
    TokenType_TAG_KwTrue,
    TokenType_TAG_KwFalse,
    TokenType_TAG_KwPriv,
    TokenType_TAG_Error
};
typedef struct TokenType TokenType;
typedef struct Token Token;
typedef struct Map__Str_TokenType Map__Str_TokenType;
typedef struct Vec__SourceDiagnostic Vec__SourceDiagnostic;
typedef struct Vec__Token Vec__Token;
typedef struct Vec__TokenType Vec__TokenType;
typedef struct Option__ref_mut_Declaration Option__ref_mut_Declaration;
typedef struct SymbolPool SymbolPool;
typedef struct priv___src_self_parser_til__Parser priv___src_self_parser_til__Parser;
typedef struct priv___src_self_parser_til__ListLiteralHint priv___src_self_parser_til__ListLiteralHint;
typedef struct Vec__Vec__Str Vec__Vec__Str;
typedef struct Vec__U32 Vec__U32;
typedef struct Map__U64_U32 Map__U64_U32;
enum {
    Option__U32_TAG_None,
    Option__U32_TAG_Some
};
typedef struct Option__U32 Option__U32;
typedef struct Map__Str_Str Map__Str_Str;
typedef struct Vec__Bool Vec__Bool;
typedef struct Map__Str_Expr Map__Str_Expr;
typedef struct Set__Str Set__Str;
typedef struct Vec__U64 Vec__U64;
typedef struct EvalHeap EvalHeap;
typedef struct Vec__I64 Vec__I64;
typedef struct ReplTurn ReplTurn;
typedef struct TestErrorExpectation TestErrorExpectation;
typedef struct TestErrorCase TestErrorCase;
typedef struct RootBits RootBits;
typedef struct ParameterPlace ParameterPlace;
typedef struct ParameterEffects ParameterEffects;
typedef struct BorrowRoot BorrowRoot;
typedef struct TypeBinding TypeBinding;
typedef struct ScopeFind ScopeFind;
typedef struct TyperFuncState TyperFuncState;
typedef struct TypeScope TypeScope;
typedef struct GenericFuncSource GenericFuncSource;
typedef struct ImportUnit ImportUnit;
typedef struct BuilderFuncScratch BuilderFuncScratch;
typedef struct FfiState FfiState;
typedef struct InternedTypes InternedTypes;
typedef struct ForeignPlace ForeignPlace;
enum {
    InterpOutputStream_TAG_Stdout,
    InterpOutputStream_TAG_Stderr
};
typedef struct InterpOutputStream InterpOutputStream;
typedef struct InterpOutputEvent InterpOutputEvent;
enum {
    ComptimeOriginal_TAG_TypeBody,
    ComptimeOriginal_TAG_FunctionBody
};
typedef struct ComptimeOriginal ComptimeOriginal;
typedef struct ComptimeDefinition ComptimeDefinition;
typedef struct ComptimePreparation ComptimePreparation;
typedef struct EvalState EvalState;
typedef struct TypeInstanceArg TypeInstanceArg;
typedef struct FieldLayout FieldLayout;
typedef struct StructLayout StructLayout;
typedef struct Context Context;
typedef struct priv___src_self_context_til__HostOwnPtrProbe priv___src_self_context_til__HostOwnPtrProbe;
typedef struct Vec__TypeInstanceArg Vec__TypeInstanceArg;
typedef struct Option__priv___src_self_context_til__HostOwnPtrProbe Option__priv___src_self_context_til__HostOwnPtrProbe;
typedef struct Array__Str_n2_11 Array__Str_n2_11;
typedef struct Array__Str_n1_2 Array__Str_n1_2;
typedef struct Vec__TestErrorExpectation Vec__TestErrorExpectation;
typedef struct Vec__ParameterPlace Vec__ParameterPlace;
typedef struct Vec__BorrowRoot Vec__BorrowRoot;
typedef struct SymMap__TypeBinding SymMap__TypeBinding;
typedef struct SymMap__Dynamic SymMap__Dynamic;
typedef struct SymMap__Option__ref_mut_Expr SymMap__Option__ref_mut_Expr;
typedef struct Option__ref_mut_TypeScope Option__ref_mut_TypeScope;
typedef struct Option__ref_TypeBinding Option__ref_TypeBinding;
typedef struct Option__ref_mut_TypeBinding Option__ref_mut_TypeBinding;
typedef struct Option__ref_mut_Expr Option__ref_mut_Expr;
typedef struct Map__U32_Str Map__U32_Str;
typedef struct Map__Str_FFIEntryBox Map__Str_FFIEntryBox;
typedef struct Map__Str_ExprPtrBox Map__Str_ExprPtrBox;
typedef struct Map__Str_FFITypePtrBox Map__Str_FFITypePtrBox;
typedef struct Map__Str_NativeCallableThunk Map__Str_NativeCallableThunk;
typedef struct Map__Str_FuncSig Map__Str_FuncSig;
typedef struct Vec__UPtr Vec__UPtr;
typedef struct Vec__ComptimeDefinition Vec__ComptimeDefinition;
typedef struct Option__ref_mut_Scope Option__ref_mut_Scope;
enum {
    Option__I64_TAG_None,
    Option__I64_TAG_Some
};
typedef struct Option__I64 Option__I64;
typedef struct Map__UPtr_Str Map__UPtr_Str;
typedef struct Vec__InterpOutputEvent Vec__InterpOutputEvent;
typedef struct Map__UPtr_ForeignPlace Map__UPtr_ForeignPlace;
typedef struct Vec__FieldLayout Vec__FieldLayout;
typedef struct Vec__TestErrorCase Vec__TestErrorCase;
typedef struct Map__Str_Mode Map__Str_Mode;
typedef struct Option__ComptimePreparation Option__ComptimePreparation;
typedef struct Map__Str_FuncType Map__Str_FuncType;
typedef struct Option__Scope Option__Scope;
typedef struct Map__Str_ImportUnit Map__Str_ImportUnit;
typedef struct Map__Str_Vec__TypeInstanceArg Map__Str_Vec__TypeInstanceArg;
typedef struct Map__Str_Vec__I64 Map__Str_Vec__I64;
typedef struct Map__UPtr_RootBits Map__UPtr_RootBits;
typedef struct Map__UPtr_ParameterEffects Map__UPtr_ParameterEffects;
typedef struct Map__Str_Type Map__Str_Type;
typedef struct Vec__ReplTurn Vec__ReplTurn;
typedef struct Map__Str_StructLayout Map__Str_StructLayout;
typedef struct Set__U32 Set__U32;
typedef struct Map__Str_I64 Map__Str_I64;
typedef struct Map__Str_Vec__Str Map__Str_Vec__Str;
typedef struct HashMap__Str_Str HashMap__Str_Str;
typedef struct HashMap__Str_USize HashMap__Str_USize;
typedef struct Map__Str_Bool Map__Str_Bool;
typedef struct Map__Str_Dynamic Map__Str_Dynamic;
typedef struct Option__ref_Expr Option__ref_Expr;
typedef struct Vec__TypeBinding Vec__TypeBinding;
typedef struct Vec__Option__ref_mut_Expr Vec__Option__ref_mut_Expr;
typedef struct Vec__FFIEntryBox Vec__FFIEntryBox;
typedef struct Vec__ExprPtrBox Vec__ExprPtrBox;
typedef struct Vec__FFITypePtrBox Vec__FFITypePtrBox;
typedef struct Vec__NativeCallableThunk Vec__NativeCallableThunk;
typedef struct Vec__FuncSig Vec__FuncSig;
typedef struct Vec__ForeignPlace Vec__ForeignPlace;
typedef struct Vec__Mode Vec__Mode;
typedef struct Vec__FuncType Vec__FuncType;
typedef struct Vec__ImportUnit Vec__ImportUnit;
typedef struct Vec__Vec__TypeInstanceArg Vec__Vec__TypeInstanceArg;
typedef struct Vec__Vec__I64 Vec__Vec__I64;
typedef struct Vec__RootBits Vec__RootBits;
typedef struct Vec__ParameterEffects Vec__ParameterEffects;
typedef struct Vec__Type Vec__Type;
typedef struct Vec__StructLayout Vec__StructLayout;
typedef struct Option__ref_Mode Option__ref_Mode;
typedef struct GenericSources GenericSources;
typedef struct Array__Str_n2_10 Array__Str_n2_10;
typedef struct Array__Str_n2_12 Array__Str_n2_12;
typedef struct Array__Str_n1_3 Array__Str_n1_3;
typedef struct Map__U32_USize Map__U32_USize;
typedef struct Map__Str_GenericFuncSource Map__Str_GenericFuncSource;
typedef struct Vec__GenericFuncSource Vec__GenericFuncSource;
enum {
    Lang_TAG_C,
    Lang_TAG_HolyC,
    Lang_TAG_TIL
};
typedef struct Lang Lang;
enum {
    Target_TAG_LinuxX64,
    Target_TAG_LinuxArm64,
    Target_TAG_LinuxRiscv64,
    Target_TAG_LinuxX86,
    Target_TAG_LinuxArm32,
    Target_TAG_LinuxRiscv32,
    Target_TAG_WindowsX64,
    Target_TAG_WindowsX86,
    Target_TAG_MacosX64,
    Target_TAG_MacosArm64,
    Target_TAG_AndroidX64,
    Target_TAG_AndroidArm64,
    Target_TAG_Wasm32,
    Target_TAG_TempleosX86
};
typedef struct Target Target;
typedef struct TargetCpu TargetCpu;
typedef struct priv___src_self_typer_til__CtorArg priv___src_self_typer_til__CtorArg;
typedef struct priv___src_self_typer_til__ReturnEscapeRoots priv___src_self_typer_til__ReturnEscapeRoots;
typedef struct FactIndex FactIndex;
typedef struct DepositAcc DepositAcc;
typedef struct priv___src_self_typer_til__ParameterPlaces priv___src_self_typer_til__ParameterPlaces;
typedef struct priv___src_self_typer_til__CoverageNode priv___src_self_typer_til__CoverageNode;
typedef struct Vec__priv___src_self_typer_til__CtorArg Vec__priv___src_self_typer_til__CtorArg;
typedef struct Option__ref_Map__UPtr_ParameterEffects Option__ref_Map__UPtr_ParameterEffects;
typedef struct Option__ref_Vec__UPtr Option__ref_Vec__UPtr;
typedef struct Map__Str_RootBits Map__Str_RootBits;
typedef struct Map__Str_priv___src_self_typer_til__ParameterPlaces Map__Str_priv___src_self_typer_til__ParameterPlaces;
typedef struct Vec__priv___src_self_typer_til__CoverageNode Vec__priv___src_self_typer_til__CoverageNode;
typedef struct Vec__priv___src_self_typer_til__ParameterPlaces Vec__priv___src_self_typer_til__ParameterPlaces;
typedef struct PendingRefBinding PendingRefBinding;
typedef struct priv___src_self_desugarer_til__StmtDesugarNeeds priv___src_self_desugarer_til__StmtDesugarNeeds;
typedef struct Vec__I32 Vec__I32;
typedef struct Vec__PendingRefBinding Vec__PendingRefBinding;
typedef struct priv___src_self_garbager_til__LocalInfo priv___src_self_garbager_til__LocalInfo;
typedef struct priv___src_self_garbager_til__GcCfgBlock priv___src_self_garbager_til__GcCfgBlock;
typedef struct priv___src_self_garbager_til__GcFlowKills priv___src_self_garbager_til__GcFlowKills;
typedef struct priv___src_self_garbager_til__GcFlowTable priv___src_self_garbager_til__GcFlowTable;
typedef struct priv___src_self_garbager_til__GcAssignVerdicts priv___src_self_garbager_til__GcAssignVerdicts;
typedef struct priv___src_self_garbager_til__BodyFacts priv___src_self_garbager_til__BodyFacts;
typedef struct priv___src_self_garbager_til__GcBorrowEdge priv___src_self_garbager_til__GcBorrowEdge;
typedef struct priv___src_self_garbager_til__ReferenceNameChange priv___src_self_garbager_til__ReferenceNameChange;
typedef struct priv___src_self_garbager_til__ReferenceLoans priv___src_self_garbager_til__ReferenceLoans;
typedef struct priv___src_self_garbager_til__GcDeposit priv___src_self_garbager_til__GcDeposit;
typedef struct Vec__priv___src_self_garbager_til__ReferenceNameChange Vec__priv___src_self_garbager_til__ReferenceNameChange;
typedef struct Vec__priv___src_self_garbager_til__GcBorrowEdge Vec__priv___src_self_garbager_til__GcBorrowEdge;
typedef struct Vec__U8 Vec__U8;
typedef struct Vec__priv___src_self_garbager_til__LocalInfo Vec__priv___src_self_garbager_til__LocalInfo;
typedef struct Set__UPtr Set__UPtr;
typedef struct Vec__priv___src_self_garbager_til__GcCfgBlock Vec__priv___src_self_garbager_til__GcCfgBlock;
typedef struct Vec__priv___src_self_garbager_til__GcDeposit Vec__priv___src_self_garbager_til__GcDeposit;
typedef struct Option__ref_FunctionDef Option__ref_FunctionDef;
typedef struct priv___src_self_scavenger_til__DeclRef priv___src_self_scavenger_til__DeclRef;
typedef struct SymMap__U8 SymMap__U8;
typedef struct Map__Str_priv___src_self_scavenger_til__DeclRef Map__Str_priv___src_self_scavenger_til__DeclRef;
typedef struct Vec__priv___src_self_scavenger_til__DeclRef Vec__priv___src_self_scavenger_til__DeclRef;
typedef struct ProgramUnit ProgramUnit;
typedef struct TargetLink TargetLink;
typedef struct LoadedProgram LoadedProgram;
typedef struct DocMeta DocMeta;
typedef struct priv___src_self_loader_til__ImportNames priv___src_self_loader_til__ImportNames;
typedef struct priv___src_self_loader_til__ImportEdge priv___src_self_loader_til__ImportEdge;
typedef struct priv___src_self_loader_til__ImportCheckEntry priv___src_self_loader_til__ImportCheckEntry;
enum {
    priv___src_self_loader_til__TestErrorStage_TAG_Register,
    priv___src_self_loader_til__TestErrorStage_TAG_SettleClaimed,
    priv___src_self_loader_til__TestErrorStage_TAG_SettleAll
};
typedef struct priv___src_self_loader_til__TestErrorStage priv___src_self_loader_til__TestErrorStage;
typedef struct Vec__TargetLink Vec__TargetLink;
typedef struct Vec__ProgramUnit Vec__ProgramUnit;
typedef struct Map__Str_Set__Str Map__Str_Set__Str;
typedef struct Vec__priv___src_self_loader_til__ImportEdge Vec__priv___src_self_loader_til__ImportEdge;
typedef struct Vec__priv___src_self_loader_til__ImportCheckEntry Vec__priv___src_self_loader_til__ImportCheckEntry;
typedef struct Vec__Set__Str Vec__Set__Str;
typedef struct priv___src_self_codegen_c_codegen_til__COutput priv___src_self_codegen_c_codegen_til__COutput;
typedef struct priv___src_self_codegen_c_codegen_til__JniErrSlot priv___src_self_codegen_c_codegen_til__JniErrSlot;
typedef struct priv___src_self_codegen_c_codegen_til__JniTypes priv___src_self_codegen_c_codegen_til__JniTypes;
typedef struct priv___src_self_codegen_c_codegen_til__JniInit priv___src_self_codegen_c_codegen_til__JniInit;
typedef struct priv___src_self_codegen_c_codegen_til__JniMember priv___src_self_codegen_c_codegen_til__JniMember;
typedef struct priv___src_self_codegen_c_codegen_til__JniCbErr priv___src_self_codegen_c_codegen_til__JniCbErr;
typedef struct priv___src_self_codegen_c_codegen_til__CHelpers priv___src_self_codegen_c_codegen_til__CHelpers;
typedef struct priv___src_self_codegen_c_codegen_til__CollectionInfo priv___src_self_codegen_c_codegen_til__CollectionInfo;
typedef struct priv___src_self_codegen_c_codegen_til__DynCallInfo priv___src_self_codegen_c_codegen_til__DynCallInfo;
typedef struct priv___src_self_codegen_c_codegen_til__BuilderFuncSites priv___src_self_codegen_c_codegen_til__BuilderFuncSites;
typedef struct Array__Str_n1_6 Array__Str_n1_6;
typedef struct Set__USize Set__USize;
typedef struct Vec__priv___src_self_codegen_c_codegen_til__DynCallInfo Vec__priv___src_self_codegen_c_codegen_til__DynCallInfo;
typedef struct Vec__priv___src_self_codegen_c_codegen_til__CollectionInfo Vec__priv___src_self_codegen_c_codegen_til__CollectionInfo;
typedef struct Map__UPtr_priv___src_self_codegen_c_codegen_til__BuilderFuncSites Map__UPtr_priv___src_self_codegen_c_codegen_til__BuilderFuncSites;
typedef struct Vec__priv___src_self_codegen_c_codegen_til__BuilderFuncSites Vec__priv___src_self_codegen_c_codegen_til__BuilderFuncSites;
typedef struct priv___src_self_codegen_mlir_codegen_til__MlirBinding priv___src_self_codegen_mlir_codegen_til__MlirBinding;
typedef struct priv___src_self_codegen_mlir_codegen_til__MlirCallable priv___src_self_codegen_mlir_codegen_til__MlirCallable;
typedef struct priv___src_self_codegen_mlir_codegen_til__MlirState priv___src_self_codegen_mlir_codegen_til__MlirState;
typedef struct priv___src_self_codegen_mlir_codegen_til__MlirGlobal priv___src_self_codegen_mlir_codegen_til__MlirGlobal;
typedef struct priv___src_self_codegen_mlir_codegen_til__MlirLlvmSignature priv___src_self_codegen_mlir_codegen_til__MlirLlvmSignature;
typedef struct priv___src_self_codegen_mlir_codegen_til__MlirLlvmAbi priv___src_self_codegen_mlir_codegen_til__MlirLlvmAbi;
typedef struct Map__Str_U64 Map__Str_U64;
enum {
    Option__U64_TAG_None,
    Option__U64_TAG_Some
};
typedef struct Option__U64 Option__U64;
enum {
    Option__Bool_TAG_None,
    Option__Bool_TAG_Some
};
typedef struct Option__Bool Option__Bool;
typedef struct Vec__priv___src_self_codegen_mlir_codegen_til__MlirGlobal Vec__priv___src_self_codegen_mlir_codegen_til__MlirGlobal;
typedef struct Map__UPtr_priv___src_self_codegen_mlir_codegen_til__MlirCallable Map__UPtr_priv___src_self_codegen_mlir_codegen_til__MlirCallable;
typedef struct Map__Str_UPtr Map__Str_UPtr;
typedef struct Vec__priv___src_self_codegen_mlir_codegen_til__MlirCallable Vec__priv___src_self_codegen_mlir_codegen_til__MlirCallable;
typedef struct Map__Str_priv___src_self_codegen_mlir_codegen_til__MlirBinding Map__Str_priv___src_self_codegen_mlir_codegen_til__MlirBinding;
typedef struct Option__priv___src_self_codegen_mlir_codegen_til__MlirLlvmSignature Option__priv___src_self_codegen_mlir_codegen_til__MlirLlvmSignature;
typedef struct Map__Str_priv___src_self_codegen_mlir_codegen_til__MlirLlvmAbi Map__Str_priv___src_self_codegen_mlir_codegen_til__MlirLlvmAbi;
typedef struct Vec__priv___src_self_codegen_mlir_codegen_til__MlirBinding Vec__priv___src_self_codegen_mlir_codegen_til__MlirBinding;
typedef struct Vec__priv___src_self_codegen_mlir_codegen_til__MlirLlvmAbi Vec__priv___src_self_codegen_mlir_codegen_til__MlirLlvmAbi;
typedef struct priv___src_self_codegen_fasm_codegen_til__FasmDefinition priv___src_self_codegen_fasm_codegen_til__FasmDefinition;
typedef struct priv___src_self_codegen_fasm_codegen_til__FasmGlobal priv___src_self_codegen_fasm_codegen_til__FasmGlobal;
typedef struct priv___src_self_codegen_fasm_codegen_til__FasmProgram priv___src_self_codegen_fasm_codegen_til__FasmProgram;
typedef struct priv___src_self_codegen_fasm_codegen_til__FasmState priv___src_self_codegen_fasm_codegen_til__FasmState;
typedef struct Map__Str_priv___src_self_codegen_fasm_codegen_til__FasmDefinition Map__Str_priv___src_self_codegen_fasm_codegen_til__FasmDefinition;
typedef struct Map__Str_priv___src_self_codegen_fasm_codegen_til__FasmGlobal Map__Str_priv___src_self_codegen_fasm_codegen_til__FasmGlobal;
typedef struct Vec__priv___src_self_codegen_fasm_codegen_til__FasmDefinition Vec__priv___src_self_codegen_fasm_codegen_til__FasmDefinition;
typedef struct Vec__priv___src_self_codegen_fasm_codegen_til__FasmGlobal Vec__priv___src_self_codegen_fasm_codegen_til__FasmGlobal;
typedef struct priv___src_self_codegen_holyc_codegen_til__HolyCEmitState priv___src_self_codegen_holyc_codegen_til__HolyCEmitState;
typedef struct priv___src_self_codegen_holyc_codegen_til__HolyCLocalState priv___src_self_codegen_holyc_codegen_til__HolyCLocalState;
typedef struct Array__Str_n2_17 Array__Str_n2_17;
typedef struct Array__Str_n2_14 Array__Str_n2_14;
typedef struct Array__Str_n1_4 Array__Str_n1_4;
typedef struct Map__Str_Map__Str_Bool Map__Str_Map__Str_Bool;
typedef struct Map__Str_Set__USize Map__Str_Set__USize;
typedef struct Vec__Map__Str_Bool Vec__Map__Str_Bool;
typedef struct Vec__Set__USize Vec__Set__USize;
typedef struct priv___src_self_codegen_theme_codegen_til__ThemeColorSpec priv___src_self_codegen_theme_codegen_til__ThemeColorSpec;
typedef struct priv___src_self_codegen_theme_codegen_til__ThemeSpec priv___src_self_codegen_theme_codegen_til__ThemeSpec;
typedef struct Vec__priv___src_self_codegen_theme_codegen_til__ThemeColorSpec Vec__priv___src_self_codegen_theme_codegen_til__ThemeColorSpec;
typedef struct _ffi_type ffi_type;
typedef struct InterpCallableBox InterpCallableBox;
typedef struct priv___src_self_interpreter_til__ExternalRefSlot priv___src_self_interpreter_til__ExternalRefSlot;
typedef struct HeapBinding HeapBinding;
typedef struct Scope Scope;
typedef struct priv___src_self_interpreter_til__InterpSharedI64 priv___src_self_interpreter_til__InterpSharedI64;
typedef struct InterpSession InterpSession;
typedef struct TilVmError TilVmError;
typedef struct TilVmCallback TilVmCallback;
typedef struct priv___src_self_interpreter_til__RawResultInfo priv___src_self_interpreter_til__RawResultInfo;
typedef struct priv___src_self_interpreter_til__InterfaceCallBox priv___src_self_interpreter_til__InterfaceCallBox;
typedef struct priv___src_self_interpreter_til__DynPtrBox priv___src_self_interpreter_til__DynPtrBox;
typedef struct priv___src_self_interpreter_til__InterpAlias priv___src_self_interpreter_til__InterpAlias;
typedef struct priv___src_self_interpreter_til__NativeCallablePrefix priv___src_self_interpreter_til__NativeCallablePrefix;
typedef struct NativeCallableThunk NativeCallableThunk;
typedef struct priv___src_self_interpreter_til__NativeGuestCallable priv___src_self_interpreter_til__NativeGuestCallable;
typedef struct priv___src_self_interpreter_til__NativeImportedCallable priv___src_self_interpreter_til__NativeImportedCallable;
typedef struct priv___src_self_interpreter_til__NativeCallableArgument priv___src_self_interpreter_til__NativeCallableArgument;
typedef struct priv___src_self_interpreter_til__ExtStr priv___src_self_interpreter_til__ExtStr;
typedef struct FFIEntry FFIEntry;
typedef struct FFIEntryBox FFIEntryBox;
typedef struct ExprPtrBox ExprPtrBox;
typedef struct FFITypePtrBox FFITypePtrBox;
typedef struct Option__priv___src_self_interpreter_til__InterpSharedI64 Option__priv___src_self_interpreter_til__InterpSharedI64;
typedef struct Option__ref_mut_InterpSession Option__ref_mut_InterpSession;
typedef struct Option__priv___src_self_interpreter_til__ExternalRefSlot Option__priv___src_self_interpreter_til__ExternalRefSlot;
typedef struct Vec__priv___src_self_interpreter_til__InterfaceCallBox Vec__priv___src_self_interpreter_til__InterfaceCallBox;
typedef struct Option__ref_TypeInstanceArg Option__ref_TypeInstanceArg;
typedef struct Option__ref_mut_HeapBinding Option__ref_mut_HeapBinding;
typedef struct Map__Str_HeapBinding Map__Str_HeapBinding;
typedef struct Option__ref_Dynamic Option__ref_Dynamic;
typedef struct Option__FuncSig Option__FuncSig;
typedef struct Option__ref_HeapBinding Option__ref_HeapBinding;
typedef struct Option__ref_mut_Dynamic Option__ref_mut_Dynamic;
typedef struct Vec__priv___src_self_interpreter_til__DynPtrBox Vec__priv___src_self_interpreter_til__DynPtrBox;
typedef struct Vec__priv___src_self_interpreter_til__InterpAlias Vec__priv___src_self_interpreter_til__InterpAlias;
typedef struct Option__ref_ffi_type Option__ref_ffi_type;
typedef struct Vec__priv___src_self_interpreter_til__NativeCallableArgument Vec__priv___src_self_interpreter_til__NativeCallableArgument;
typedef struct Vec__HeapBinding Vec__HeapBinding;
typedef struct priv___src_self_builder_til__BuildPaths priv___src_self_builder_til__BuildPaths;
typedef struct DocEntry DocEntry;
typedef struct DocCatalog DocCatalog;
typedef struct Array__Str_n1_5 Array__Str_n1_5;
typedef struct Vec__DocEntry Vec__DocEntry;
typedef struct priv___src_self_binder_til__DataPointer priv___src_self_binder_til__DataPointer;
typedef struct priv___src_self_binder_til__BinderState priv___src_self_binder_til__BinderState;
typedef struct priv___src_self_binder_til__AuditedDecl priv___src_self_binder_til__AuditedDecl;
typedef struct Map__Str_priv___src_self_binder_til__DataPointer Map__Str_priv___src_self_binder_til__DataPointer;
typedef struct Map__Str_priv___src_self_binder_til__AuditedDecl Map__Str_priv___src_self_binder_til__AuditedDecl;
typedef struct Vec__priv___src_self_binder_til__DataPointer Vec__priv___src_self_binder_til__DataPointer;
typedef struct Vec__priv___src_self_binder_til__AuditedDecl Vec__priv___src_self_binder_til__AuditedDecl;
enum {
    EditAction_TAG_Continue,
    EditAction_TAG_Submit,
    EditAction_TAG_Eof,
    EditAction_TAG_Bell,
    EditAction_TAG_ClearScreen
};
typedef struct EditAction EditAction;
typedef struct ReplEditor ReplEditor;
typedef struct AnsiDecoder AnsiDecoder;
typedef struct CliArgs CliArgs;

typedef TilClosure *HashFn;
typedef TilClosure *priv___src_self_interpreter_til__NativeFfiHandler;
typedef TilClosure *priv___src_self_interpreter_til__DispatchFn;

typedef struct Vec__Dynamic {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__Dynamic;


typedef struct Slice__Dynamic {
    U8 *data;
    USize count;
} Slice__Dynamic;


typedef struct Str {
    TIL_OWN_PTR(I8) c_str;
    USize count;
    USize cap;
} Str;


typedef struct OutOfBounds {
    char _;
} OutOfBounds;


typedef struct KeyNotFound {
    char _;
} KeyNotFound;


typedef struct Vec__Str {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__Str;


typedef struct Slice__Str {
    U8 *data;
    USize count;
} Slice__Str;


typedef struct Any {
    U64 iface_type_id;
    void * *iface_val;
} Any;


typedef struct Dynamic {
    char _;
} Dynamic;












typedef struct DivideByZero {
    Str msg;
} DivideByZero;


typedef struct IntegerOverflow {
    Str msg;
} IntegerOverflow;



struct Primitive {
    U8 tag;
};

struct Type {
    U8 tag;
    union {
        Str Struct;
        Str Enum;
        Str Custom;
        Primitive Primitive;
        Str FuncPtrSig;
        U32 StructSym;
        U32 EnumSym;
        U32 CustomSym;
        U32 FuncPtrSigSym;
        void *_til_payload_align;
    } data;
};

struct FuncType {
    U8 tag;
};

struct OwnType {
    U8 tag;
};

struct GcStorage {
    U8 tag;
};

struct Option__Expr {
    TIL_OWN_PTR(Expr) data;
};

typedef struct Declaration {
    Str name;
    Str doc;
    Bool is_mut;
    Bool redundant_mut;
    Bool is_priv;
    Bool used;
    OwnType own_type;
    Type til_type;
    Option__Expr default_value;
    Str orig_name;
    GcStorage gc_storage;
    Str external_symbol;
    Bool infer_call_ownership;
    Str bounds;
    Type annotated;
    Bool auto_shallow;
    Bool runtime_type_param;
    Bool referent_mut;
    Bool ref_slot_explicit;
    U32 name_line;
    U32 name_col;
} Declaration;


typedef struct FCallData {
    Bool constfold_value;
    Bool does_throw;
    Bool is_bang;
    U64 own_args;
    U64 keep_outer_args;
    Bool swap_replace;
    Type til_type;
    U64 ref_args;
    U64 splat_args;
    Bool is_subscript;
    Bool is_throw_default;
    Bool iface_box_owns_payload;
    Bool propagates_error;
    Bool panic_on_error;
    Bool is_bang_check;
    U32 cast_path;
    Bool storage_size_read;
    U64 ref_mut_args;
} FCallData;


typedef struct LiteralNumData {
    Str text;
    Type til_type;
} LiteralNumData;


typedef struct IdentData {
    U32 name;
    Type til_type;
} IdentData;


typedef struct FieldAccessData {
    U32 name;
    Type til_type;
} FieldAccessData;


typedef struct StructDef {
    TIL_OWN_PTR(Vec__Declaration) fields;
    TIL_OWN_PTR(Vec__Declaration) ns_decls;
    TIL_OWN_PTR(Map__Str_USize) fields_index;
    TIL_OWN_PTR(Map__Str_USize) ns_index;
    Str c_tag;
    Bool is_interface;
    Bool interface_ns_marker;
    Str implements_name;
    USize simd_width;
} StructDef;


typedef struct VariantDef {
    Str name;
    Str doc;
    Str payload_type;
    Bool payload_const;
    I64 tag_value;
    Bool payload_ref;
    Bool payload_funcsig;
    Bool payload_ref_mut;
} VariantDef;


typedef struct AssignData {
    Str name;
    Bool save_old_delete;
    Bool is_payload_alias;
    Bool rebinds_reference;
    Bool swap_replace;
    Bool is_move;
} AssignData;


typedef struct FieldAssignData {
    Str name;
    Bool save_old_delete;
    Bool transfers_own;
    Bool is_move;
} FieldAssignData;


typedef struct ForInData {
    Str name;
    Bool is_mut;
    Type til_type;
    Str name2;
    Bool is_mut2;
    Type til_type2;
} ForInData;


struct Literal {
    U8 tag;
    union {
        Str Str;
        LiteralNumData Num;
        Bool Bool;
        void *_til_payload_align;
    } data;
};

typedef struct MatchData {
    Type til_type;
    Str result_temp;
} MatchData;


typedef struct CaseData {
    USize pattern_count;
} CaseData;


typedef struct PrecomputedSequenceData {
    Type til_type;
    Type element_type;
    USize capacity;
    USize ordinal;
} PrecomputedSequenceData;


struct Option__ref_Declaration {
    Declaration *data;
};

struct Option__ref_Str {
    Str *data;
};

typedef struct Vec__VariantDef {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__VariantDef;


typedef struct Vec__Declaration {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__Declaration;


typedef struct Vec__Expr {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__Expr;


typedef struct Vec__USize {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__USize;


typedef struct Tuple {
    TIL_OWN_PTR(U8) data;
    USize total_size;
    USize cap;
    Vec__Str type_names;
    Vec__USize type_sizes;
} Tuple;


typedef struct Vec__Tuple {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__Tuple;


typedef struct Range {
    U64 start;
    U64 end;
} Range;


typedef struct FileError {
    Str operation;
    Str path;
    I32 code;
    Str message;
} FileError;


typedef struct File {
    U8 *handle;
    Str path;
    Bool is_open;
    Bool is_write;
    Bool is_update;
} File;


typedef struct Dir {
    U8 *handle;
    Str path;
    Bool is_open;
} Dir;


struct Option__Str {
    U8 tag;
    union {
        Str Some;
        void *_til_payload_align;
    } data;
};

typedef struct Cmd {
    U8 *handle;
} Cmd;


struct DiagnosticPhase {
    U8 tag;
};

struct DiagnosticSeverity {
    U8 tag;
};

typedef struct SourceDiagnostic {
    DiagnosticPhase phase;
    DiagnosticSeverity severity;
    Str path;
    U32 line;
    U32 col;
    Str message;
    Bool located;
} SourceDiagnostic;


struct TokenType {
    U8 tag;
};

typedef struct Token {
    TokenType type;
    USize start;
    USize len;
    U32 line;
    U32 col;
} Token;


typedef struct Vec__SourceDiagnostic {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__SourceDiagnostic;


typedef struct Vec__Token {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__Token;


typedef struct Vec__TokenType {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__TokenType;


struct Option__ref_mut_Declaration {
    Declaration *data;
};

typedef struct priv___src_self_parser_til__ListLiteralHint {
    Str container;
    Str elem_type;
    Str length;
    Bool slice;
} priv___src_self_parser_til__ListLiteralHint;


typedef struct Vec__Vec__Str {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__Vec__Str;


typedef struct Vec__U32 {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__U32;


struct Option__U32 {
    U8 tag;
    union {
        U32 Some;
        void *_til_payload_align;
    } data;
};

typedef struct Map__Str_Str {
    Vec__Str keys;
    Vec__Str values;
} Map__Str_Str;


typedef struct Vec__Bool {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__Bool;


typedef struct Map__Str_Expr {
    Vec__Str keys;
    Vec__Expr values;
} Map__Str_Expr;


typedef struct Set__Str {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Set__Str;


typedef struct Vec__U64 {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__U64;


typedef struct EvalHeap {
    U8 unused;
} EvalHeap;


typedef struct Vec__I64 {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__I64;


typedef struct ReplTurn {
    U32 prior_lines;
    U32 echo_columns;
} ReplTurn;


typedef struct TestErrorExpectation {
    Str text;
    Str path;
    Str real_path;
    Bool has_line;
    I64 line;
    I64 col;
    DiagnosticSeverity severity;
    Str message;
} TestErrorExpectation;


typedef struct RootBits {
    U64 alias;
    U64 into;
    U64 carried;
    Bool global_storage;
} RootBits;


typedef struct ParameterPlace {
    USize parameter;
    Str field;
} ParameterPlace;


typedef struct BorrowRoot {
    Str name;
    Str path;
    U32 line;
    U32 col;
    Bool carried;
    Bool deposited;
    Str field;
    Bool temporary;
    Bool through_view;
    Bool captured;
} BorrowRoot;


struct ScopeFind {
    TIL_OWN_PTR(TypeBinding) data;
};

typedef struct GenericFuncSource {
    Str name;
    Str path;
    Bool is_priv;
    Str identity_name;
} GenericFuncSource;


struct InterpOutputStream {
    U8 tag;
};

typedef struct InterpOutputEvent {
    InterpOutputStream stream;
    Str text;
} InterpOutputEvent;


struct ComptimeOriginal {
    U8 tag;
    union {
        Expr *TypeBody;
        Expr *FunctionBody;
        void *_til_payload_align;
    } data;
};

typedef struct ComptimeDefinition {
    Str name;
    ComptimeOriginal original;
} ComptimeDefinition;


typedef struct TypeInstanceArg {
    Str name;
    Bool is_ref;
} TypeInstanceArg;


typedef struct FieldLayout {
    USize offset;
    USize size;
    Str struct_name;
    OwnType own_type;
    Bool is_str;
    Bool is_enum;
    Bool is_funcptr;
    Bool is_cptr;
    USize owned_scalar_size;
} FieldLayout;


typedef struct priv___src_self_context_til__HostOwnPtrProbe {
    TIL_OWN_PTR(U8) p;
} priv___src_self_context_til__HostOwnPtrProbe;


typedef struct Vec__TypeInstanceArg {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__TypeInstanceArg;


struct Option__priv___src_self_context_til__HostOwnPtrProbe {
    TIL_OWN_PTR(priv___src_self_context_til__HostOwnPtrProbe) data;
};

typedef struct Array__Str_n2_11 {
    TIL_OWN_PTR(U8) data;
} Array__Str_n2_11;


typedef struct Array__Str_n1_2 {
    TIL_OWN_PTR(U8) data;
} Array__Str_n1_2;


typedef struct Vec__TestErrorExpectation {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__TestErrorExpectation;


typedef struct Vec__ParameterPlace {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__ParameterPlace;


typedef struct Vec__BorrowRoot {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__BorrowRoot;


typedef struct SymMap__Dynamic {
    Vec__U32 keys;
    Vec__Dynamic values;
    Vec__U32 slots;
} SymMap__Dynamic;


struct Option__ref_mut_TypeScope {
    TypeScope *data;
};

struct Option__ref_TypeBinding {
    TypeBinding *data;
};

struct Option__ref_mut_TypeBinding {
    TypeBinding *data;
};

struct Option__ref_mut_Expr {
    Expr *data;
};

typedef struct Map__U32_Str {
    Vec__U32 keys;
    Vec__Str values;
} Map__U32_Str;


typedef struct Vec__UPtr {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__UPtr;


typedef struct Vec__ComptimeDefinition {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__ComptimeDefinition;


struct Option__ref_mut_Scope {
    Scope *data;
};

struct Option__I64 {
    U8 tag;
    union {
        I64 Some;
        void *_til_payload_align;
    } data;
};

typedef struct Map__UPtr_Str {
    Vec__UPtr keys;
    Vec__Str values;
} Map__UPtr_Str;


typedef struct Vec__InterpOutputEvent {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__InterpOutputEvent;


typedef struct Vec__FieldLayout {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__FieldLayout;


typedef struct Vec__TestErrorCase {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__TestErrorCase;


struct Option__ComptimePreparation {
    TIL_OWN_PTR(ComptimePreparation) data;
};

struct Option__Scope {
    TIL_OWN_PTR(Scope) data;
};

typedef struct Vec__ReplTurn {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__ReplTurn;


typedef struct Set__U32 {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Set__U32;


typedef struct Map__Str_I64 {
    Vec__Str keys;
    Vec__I64 values;
} Map__Str_I64;


typedef struct Map__Str_Vec__Str {
    Vec__Str keys;
    Vec__Vec__Str values;
} Map__Str_Vec__Str;


typedef struct HashMap__Str_Str {
    Vec__Str keys;
    Vec__Str values;
    Vec__I64 buckets;
    Vec__I64 nexts;
    Vec__U64 hashes;
} HashMap__Str_Str;


typedef struct HashMap__Str_USize {
    Vec__Str keys;
    Vec__USize values;
    Vec__I64 buckets;
    Vec__I64 nexts;
    Vec__U64 hashes;
} HashMap__Str_USize;


typedef struct Map__Str_Bool {
    Vec__Str keys;
    Vec__Bool values;
} Map__Str_Bool;


typedef struct Map__Str_Dynamic {
    Vec__Str keys;
    Vec__Dynamic values;
} Map__Str_Dynamic;


struct Option__ref_Expr {
    Expr *data;
};

typedef struct Vec__TypeBinding {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__TypeBinding;


typedef struct Vec__Option__ref_mut_Expr {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__Option__ref_mut_Expr;


typedef struct Vec__FFIEntryBox {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__FFIEntryBox;


typedef struct Vec__ExprPtrBox {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__ExprPtrBox;


typedef struct Vec__FFITypePtrBox {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__FFITypePtrBox;


typedef struct Vec__NativeCallableThunk {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__NativeCallableThunk;


typedef struct Vec__FuncSig {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__FuncSig;


typedef struct Vec__ForeignPlace {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__ForeignPlace;


typedef struct Vec__Mode {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__Mode;


typedef struct Vec__FuncType {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__FuncType;


typedef struct Vec__ImportUnit {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__ImportUnit;


typedef struct Vec__Vec__TypeInstanceArg {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__Vec__TypeInstanceArg;


typedef struct Vec__Vec__I64 {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__Vec__I64;


typedef struct Vec__RootBits {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__RootBits;


typedef struct Vec__ParameterEffects {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__ParameterEffects;


typedef struct Vec__Type {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__Type;


typedef struct Vec__StructLayout {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__StructLayout;


struct Option__ref_Mode {
    Mode *data;
};

typedef struct Array__Str_n2_10 {
    TIL_OWN_PTR(U8) data;
} Array__Str_n2_10;


typedef struct Array__Str_n2_12 {
    TIL_OWN_PTR(U8) data;
} Array__Str_n2_12;


typedef struct Array__Str_n1_3 {
    TIL_OWN_PTR(U8) data;
} Array__Str_n1_3;


typedef struct Map__U32_USize {
    Vec__U32 keys;
    Vec__USize values;
} Map__U32_USize;


typedef struct Vec__GenericFuncSource {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__GenericFuncSource;


struct Lang {
    U8 tag;
};

struct Target {
    U8 tag;
};

typedef struct TargetCpu {
    Str name;
    USize simd_bits;
    Str c_flags;
} TargetCpu;


struct priv___src_self_typer_til__CtorArg {
    TIL_OWN_PTR(Expr) data;
};

typedef struct priv___src_self_typer_til__ReturnEscapeRoots {
    Vec__BorrowRoot direct;
    Vec__BorrowRoot indirect;
} priv___src_self_typer_til__ReturnEscapeRoots;


typedef struct priv___src_self_typer_til__ParameterPlaces {
    Vec__ParameterPlace values;
    Bool is_reference;
} priv___src_self_typer_til__ParameterPlaces;


typedef struct Vec__priv___src_self_typer_til__CtorArg {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__priv___src_self_typer_til__CtorArg;


struct Option__ref_Map__UPtr_ParameterEffects {
    Map__UPtr_ParameterEffects *data;
};

struct Option__ref_Vec__UPtr {
    Vec__UPtr *data;
};

typedef struct Map__Str_RootBits {
    Vec__Str keys;
    Vec__RootBits values;
} Map__Str_RootBits;


typedef struct Vec__priv___src_self_typer_til__CoverageNode {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__priv___src_self_typer_til__CoverageNode;


typedef struct Vec__priv___src_self_typer_til__ParameterPlaces {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__priv___src_self_typer_til__ParameterPlaces;


typedef struct PendingRefBinding {
    Str name;
    Vec__Str throw_types;
    U32 line;
    U32 col;
} PendingRefBinding;


typedef struct priv___src_self_desugarer_til__StmtDesugarNeeds {
    Bool array_vec;
    Bool variadic;
    Bool kwargs;
} priv___src_self_desugarer_til__StmtDesugarNeeds;


typedef struct Vec__I32 {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__I32;


typedef struct Vec__PendingRefBinding {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__PendingRefBinding;


typedef struct priv___src_self_garbager_til__LocalInfo {
    Str name;
    Type type;
    I64 decl_index;
    I64 last_use;
    Bool is_str_view;
    Str str_view_base;
    I64 own_transfer;
    Bool has_transfer;
    Bool skip_scope_delete;
    Bool is_heap;
    Bool dtor_transfer;
    Bool shallow_copy_transfer;
    Bool raw_alloc;
} priv___src_self_garbager_til__LocalInfo;


typedef struct priv___src_self_garbager_til__GcCfgBlock {
    Option__ref_Expr body;
    I32 start;
    I32 end;
    Bool is_root;
    Vec__I32 succs;
} priv___src_self_garbager_til__GcCfgBlock;


typedef struct priv___src_self_garbager_til__GcFlowKills {
    USize words;
    Vec__U64 owned;
    Vec__U64 moved;
} priv___src_self_garbager_til__GcFlowKills;


typedef struct priv___src_self_garbager_til__BodyFacts {
    USize words;
    USize n_stmts;
    Vec__U64 uses;
    Vec__USize use_offsets;
    Vec__USize use_words;
    Vec__U64 decls;
    Vec__U64 nested;
    Vec__U64 transfers;
    Vec__U64 reassigns;
    Bool has_reference_decls;
    Vec__U64 escapes;
    Vec__Str def_names;
    Vec__I64 def_bits;
    Vec__Bool directives;
} priv___src_self_garbager_til__BodyFacts;


typedef struct priv___src_self_garbager_til__GcBorrowEdge {
    Str owner;
    Str borrower;
    I64 fixed_reach;
    I64 created_at;
    Str place;
    Bool any_payload;
} priv___src_self_garbager_til__GcBorrowEdge;


typedef struct priv___src_self_garbager_til__ReferenceNameChange {
    Str name;
    Option__Str previous;
} priv___src_self_garbager_til__ReferenceNameChange;


typedef struct priv___src_self_garbager_til__GcDeposit {
    BorrowRoot sink;
    BorrowRoot source;
} priv___src_self_garbager_til__GcDeposit;


typedef struct Vec__priv___src_self_garbager_til__ReferenceNameChange {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__priv___src_self_garbager_til__ReferenceNameChange;


typedef struct Vec__priv___src_self_garbager_til__GcBorrowEdge {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__priv___src_self_garbager_til__GcBorrowEdge;


typedef struct Vec__U8 {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__U8;


typedef struct Vec__priv___src_self_garbager_til__LocalInfo {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__priv___src_self_garbager_til__LocalInfo;


typedef struct Set__UPtr {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Set__UPtr;


typedef struct Vec__priv___src_self_garbager_til__GcCfgBlock {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__priv___src_self_garbager_til__GcCfgBlock;


typedef struct Vec__priv___src_self_garbager_til__GcDeposit {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__priv___src_self_garbager_til__GcDeposit;


struct Option__ref_FunctionDef {
    FunctionDef *data;
};

typedef struct priv___src_self_scavenger_til__DeclRef {
    Str path;
    USize idx;
} priv___src_self_scavenger_til__DeclRef;


typedef struct SymMap__U8 {
    Vec__U32 keys;
    Vec__U8 values;
    Vec__U32 slots;
} SymMap__U8;


typedef struct Vec__priv___src_self_scavenger_til__DeclRef {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__priv___src_self_scavenger_til__DeclRef;


typedef struct ProgramUnit {
    Str path;
} ProgramUnit;


typedef struct TargetLink {
    Str arg;
    Str include_dir;
    Str targets;
    Str written;
} TargetLink;


typedef struct DocMeta {
    Str body;
    Str group;
    Str since;
    Str deprecated;
    Bool hidden;
} DocMeta;


typedef struct priv___src_self_loader_til__ImportNames {
    Map__Str_Str aliases;
    Set__Str members;
    Map__Str_Str owners;
    Set__Str restricted;
    Set__Str visible;
    Map__Str_Str public_names;
    Map__Str_Str ambiguous;
    Map__Str_Str alias_publics;
} priv___src_self_loader_til__ImportNames;


typedef struct priv___src_self_loader_til__ImportEdge {
    Str dep;
    Str alias;
    Set__Str selections;
    Bool implicit;
} priv___src_self_loader_til__ImportEdge;


typedef struct priv___src_self_loader_til__ImportCheckEntry {
    Str path;
    U32 line;
    U32 col;
    Str label;
    Str dep;
    Str decl_name;
} priv___src_self_loader_til__ImportCheckEntry;


struct priv___src_self_loader_til__TestErrorStage {
    U8 tag;
};

typedef struct Vec__TargetLink {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__TargetLink;


typedef struct Vec__ProgramUnit {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__ProgramUnit;


typedef struct Vec__priv___src_self_loader_til__ImportEdge {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__priv___src_self_loader_til__ImportEdge;


typedef struct Vec__priv___src_self_loader_til__ImportCheckEntry {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__priv___src_self_loader_til__ImportCheckEntry;


typedef struct Vec__Set__Str {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__Set__Str;


typedef struct priv___src_self_codegen_c_codegen_til__COutput {
    File file;
} priv___src_self_codegen_c_codegen_til__COutput;


typedef struct priv___src_self_codegen_c_codegen_til__JniErrSlot {
    Str c_type;
    Str msg;
    Str free_stmt;
} priv___src_self_codegen_c_codegen_til__JniErrSlot;


typedef struct priv___src_self_codegen_c_codegen_til__JniTypes {
    Set__Str handles;
    Set__Str enums;
    Set__Str callbacks;
    Str class_path;
    Bool has_strvec;
    Set__Str vecs;
    Set__Str hvecs;
} priv___src_self_codegen_c_codegen_til__JniTypes;


typedef struct priv___src_self_codegen_c_codegen_til__JniInit {
    Str code;
    Str reason;
} priv___src_self_codegen_c_codegen_til__JniInit;


typedef struct priv___src_self_codegen_c_codegen_til__JniMember {
    Str owner;
    Str name;
    Str type_name;
    Str place;
    Bool settable;
    Str guard;
} priv___src_self_codegen_c_codegen_til__JniMember;


typedef struct priv___src_self_codegen_c_codegen_til__JniCbErr {
    Str code;
    Str msg;
    Str reason;
} priv___src_self_codegen_c_codegen_til__JniCbErr;


typedef struct priv___src_self_codegen_c_codegen_til__CollectionInfo {
    Str type_name;
} priv___src_self_codegen_c_codegen_til__CollectionInfo;


typedef struct priv___src_self_codegen_c_codegen_til__DynCallInfo {
    Bool by_id;
    Str *method;
    I32 nargs;
    Bool has_return;
} priv___src_self_codegen_c_codegen_til__DynCallInfo;


typedef struct priv___src_self_codegen_c_codegen_til__BuilderFuncSites {
    Bool round_dependent;
    Set__Str sites;
} priv___src_self_codegen_c_codegen_til__BuilderFuncSites;


typedef struct Array__Str_n1_6 {
    TIL_OWN_PTR(U8) data;
} Array__Str_n1_6;


typedef struct Set__USize {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Set__USize;


typedef struct Vec__priv___src_self_codegen_c_codegen_til__DynCallInfo {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__priv___src_self_codegen_c_codegen_til__DynCallInfo;


typedef struct Vec__priv___src_self_codegen_c_codegen_til__CollectionInfo {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__priv___src_self_codegen_c_codegen_til__CollectionInfo;


typedef struct Vec__priv___src_self_codegen_c_codegen_til__BuilderFuncSites {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__priv___src_self_codegen_c_codegen_til__BuilderFuncSites;


typedef struct priv___src_self_codegen_mlir_codegen_til__MlirBinding {
    Str value;
    Str type_name;
    Bool is_mut;
    Bool is_signed;
    Bool is_ref;
    Bool is_stack;
    Bool is_local_ref;
    Bool is_dynamic;
    Str reference_slot;
    Bool owns_wrapper;
    Bool niche_box;
    U64 native_definition_id;
    U64 callable_signature_id;
} priv___src_self_codegen_mlir_codegen_til__MlirBinding;


typedef struct priv___src_self_codegen_mlir_codegen_til__MlirCallable {
    Str path;
    Str source_path;
    USize declaration;
    I64 member;
    Str name;
    Str symbol;
    Bool exported;
} priv___src_self_codegen_mlir_codegen_til__MlirCallable;


typedef struct priv___src_self_codegen_mlir_codegen_til__MlirGlobal {
    Str path;
    Str name;
    USize declaration;
    I64 member;
} priv___src_self_codegen_mlir_codegen_til__MlirGlobal;


typedef struct priv___src_self_codegen_mlir_codegen_til__MlirLlvmSignature {
    Str name;
    USize open;
    USize close;
} priv___src_self_codegen_mlir_codegen_til__MlirLlvmSignature;


typedef struct priv___src_self_codegen_mlir_codegen_til__MlirLlvmAbi {
    Vec__Str parameters;
    Str result;
} priv___src_self_codegen_mlir_codegen_til__MlirLlvmAbi;


typedef struct Map__Str_U64 {
    Vec__Str keys;
    Vec__U64 values;
} Map__Str_U64;


struct Option__U64 {
    U8 tag;
    union {
        U64 Some;
        void *_til_payload_align;
    } data;
};

struct Option__Bool {
    U8 tag;
    union {
        Bool Some;
        void *_til_payload_align;
    } data;
};

typedef struct Vec__priv___src_self_codegen_mlir_codegen_til__MlirGlobal {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__priv___src_self_codegen_mlir_codegen_til__MlirGlobal;


typedef struct Map__Str_UPtr {
    Vec__Str keys;
    Vec__UPtr values;
} Map__Str_UPtr;


typedef struct Vec__priv___src_self_codegen_mlir_codegen_til__MlirCallable {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__priv___src_self_codegen_mlir_codegen_til__MlirCallable;


struct Option__priv___src_self_codegen_mlir_codegen_til__MlirLlvmSignature {
    TIL_OWN_PTR(priv___src_self_codegen_mlir_codegen_til__MlirLlvmSignature) data;
};

typedef struct Vec__priv___src_self_codegen_mlir_codegen_til__MlirBinding {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__priv___src_self_codegen_mlir_codegen_til__MlirBinding;


typedef struct Vec__priv___src_self_codegen_mlir_codegen_til__MlirLlvmAbi {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__priv___src_self_codegen_mlir_codegen_til__MlirLlvmAbi;


typedef struct priv___src_self_codegen_fasm_codegen_til__FasmDefinition {
    Str path;
    USize declaration;
    I64 member;
    Vec__USize nested;
    Map__Str_Str capture_signatures;
} priv___src_self_codegen_fasm_codegen_til__FasmDefinition;


typedef struct priv___src_self_codegen_fasm_codegen_til__FasmGlobal {
    Str label;
    Type til_type;
    Bool address;
    Bool pointer;
    Bool boxed;
    Bool reference;
    Str signature;
} priv___src_self_codegen_fasm_codegen_til__FasmGlobal;


typedef struct Vec__priv___src_self_codegen_fasm_codegen_til__FasmDefinition {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__priv___src_self_codegen_fasm_codegen_til__FasmDefinition;


typedef struct Vec__priv___src_self_codegen_fasm_codegen_til__FasmGlobal {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__priv___src_self_codegen_fasm_codegen_til__FasmGlobal;


typedef struct priv___src_self_codegen_holyc_codegen_til__HolyCLocalState {
    Str ref_return_type;
    Str continue_label;
    Set__Str param_pointer_names;
    Set__Str caller_slot_params;
    Set__Str owned_heap_names;
    Map__Str_Str payload_names;
    Map__Str_Str pointer_types;
    Set__Str str_names;
    Set__Str str_pointer_names;
    Map__Str_Str struct_types;
    Map__Str_Str struct_pointer_types;
    Map__Str_Str callable_sigs;
    Set__Str callable_slot_names;
} priv___src_self_codegen_holyc_codegen_til__HolyCLocalState;


typedef struct Array__Str_n2_17 {
    TIL_OWN_PTR(U8) data;
} Array__Str_n2_17;


typedef struct Array__Str_n2_14 {
    TIL_OWN_PTR(U8) data;
} Array__Str_n2_14;


typedef struct Array__Str_n1_4 {
    TIL_OWN_PTR(U8) data;
} Array__Str_n1_4;


typedef struct Vec__Map__Str_Bool {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__Map__Str_Bool;


typedef struct Vec__Set__USize {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__Set__USize;


typedef struct priv___src_self_codegen_theme_codegen_til__ThemeColorSpec {
    Str name;
    Str value;
    Str note;
} priv___src_self_codegen_theme_codegen_til__ThemeColorSpec;


typedef struct Vec__priv___src_self_codegen_theme_codegen_til__ThemeColorSpec {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__priv___src_self_codegen_theme_codegen_til__ThemeColorSpec;


typedef struct _ffi_type {
    U64 size;
    U16 alignment;
    U16 type;
    U8 *elements;
} ffi_type;


typedef struct {
    I32 abi;
    U32 nargs;
    void * *arg_types;
    ffi_type *rtype;
    U32 bytes;
    U32 flags;
    U32 extra_cif_fields;
    U32 extra_cif_fields_2;
    U32 extra_cif_fields_3;
    U32 extra_cif_fields_4;
    U32 extra_cif_fields_5;
    U32 extra_cif_fields_6;
} ffi_cif;


typedef struct {
    char _;
} ffi_closure;


typedef struct InterpCallableBox {
    U64 magic;
    Expr *func_def;
    Option__Scope env;
} InterpCallableBox;


typedef struct priv___src_self_interpreter_til__ExternalRefSlot {
    UPtr address;
    Bool replaceable;
} priv___src_self_interpreter_til__ExternalRefSlot;


typedef struct priv___src_self_interpreter_til__InterpSharedI64 {
    I64 value;
} priv___src_self_interpreter_til__InterpSharedI64;


typedef struct TilVmError {
    Str phase;
    Vec__SourceDiagnostic diagnostics;
    Option__I64 exit_status;
} TilVmError;


typedef struct priv___src_self_interpreter_til__RawResultInfo {
    U8 *source_type_p;
    Bool is_ref;
    Bool is_word;
    Bool arg_deref;
} priv___src_self_interpreter_til__RawResultInfo;


typedef struct priv___src_self_interpreter_til__InterfaceCallBox {
    void * *data;
    Bool release;
} priv___src_self_interpreter_til__InterfaceCallBox;


typedef struct priv___src_self_interpreter_til__DynPtrBox {
    TIL_OWN_PTR(U8) p;
} priv___src_self_interpreter_til__DynPtrBox;


typedef struct priv___src_self_interpreter_til__InterpAlias {
    Str *name;
    Str *target;
} priv___src_self_interpreter_til__InterpAlias;


typedef struct priv___src_self_interpreter_til__NativeCallablePrefix {
    void * *call;
    void * *env;
    void * *drop;
    void * *copy;
} priv___src_self_interpreter_til__NativeCallablePrefix;


typedef struct NativeCallableThunk {
    TIL_OWN_PTR(U8) cif;
    TIL_OWN_PTR(U8) argument_types;
    void * *executable;
    void * *allocation;
} NativeCallableThunk;


typedef struct priv___src_self_interpreter_til__NativeCallableArgument {
    USize index;
    void * *slot;
    void * *source;
    void * *native;
    Bool imported;
    Bool transfers;
    Bool writable;
} priv___src_self_interpreter_til__NativeCallableArgument;


typedef struct priv___src_self_interpreter_til__ExtStr {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} priv___src_self_interpreter_til__ExtStr;


typedef struct FFIEntry {
    U8 *fn;
    Option__ref_Str return_type;
    USize nparam;
    TIL_OWN_PTR(U8) param_shallows;
    TIL_OWN_PTR(U8) param_dynamics;
    Vec__Str param_types;
    TIL_OWN_PTR(U8) param_mutables;
    TIL_OWN_PTR(U8) param_owns;
    Bool return_is_shallow;
    Bool return_is_ref;
    Bool host_layout;
    TIL_OWN_PTR(ffi_cif) cif;
    TIL_OWN_PTR(U8) arg_types;
    I64 throw_kind_index;
} FFIEntry;


typedef struct FFIEntryBox {
    TIL_OWN_PTR(U8) value;
} FFIEntryBox;


typedef struct ExprPtrBox {
    Expr *ptr;
} ExprPtrBox;


typedef struct FFITypePtrBox {
    TIL_OWN_PTR(ffi_type) ptr;
    TIL_OWN_PTR(U64) offsets;
    I32 layout_status;
} FFITypePtrBox;


struct Option__priv___src_self_interpreter_til__InterpSharedI64 {
    TIL_OWN_PTR(priv___src_self_interpreter_til__InterpSharedI64) data;
};

struct Option__ref_mut_InterpSession {
    InterpSession *data;
};

struct Option__priv___src_self_interpreter_til__ExternalRefSlot {
    TIL_OWN_PTR(priv___src_self_interpreter_til__ExternalRefSlot) data;
};

typedef struct Vec__priv___src_self_interpreter_til__InterfaceCallBox {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__priv___src_self_interpreter_til__InterfaceCallBox;


struct Option__ref_TypeInstanceArg {
    TypeInstanceArg *data;
};

struct Option__ref_mut_HeapBinding {
    HeapBinding *data;
};

struct Option__ref_Dynamic {
    void *data;
};

struct Option__FuncSig {
    TIL_OWN_PTR(FuncSig) data;
};

struct Option__ref_HeapBinding {
    HeapBinding *data;
};

struct Option__ref_mut_Dynamic {
    void *data;
};

typedef struct Vec__priv___src_self_interpreter_til__DynPtrBox {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__priv___src_self_interpreter_til__DynPtrBox;


typedef struct Vec__priv___src_self_interpreter_til__InterpAlias {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__priv___src_self_interpreter_til__InterpAlias;


struct Option__ref_ffi_type {
    ffi_type *data;
};

typedef struct Vec__priv___src_self_interpreter_til__NativeCallableArgument {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__priv___src_self_interpreter_til__NativeCallableArgument;


typedef struct Vec__HeapBinding {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__HeapBinding;


typedef struct priv___src_self_builder_til__BuildPaths {
    Str backend;
    Str name;
    Str c_path;
    Str runtime_c_path;
    Str runtime_fwd_path;
    Str bin_path;
    Str fwd_path;
    Str h_path;
    Str til_path;
    Str py_path;
    Str jni_c_path;
    Str java_path;
    Str theme_path;
    Str android_dir;
    Bool do_lib;
} priv___src_self_builder_til__BuildPaths;


typedef struct DocEntry {
    Str name;
    Str id;
    Str unit_path;
    Str group;
    Str page;
    Str body;
    Str info;
    Str since;
    Str deprecated;
} DocEntry;


typedef struct Array__Str_n1_5 {
    TIL_OWN_PTR(U8) data;
} Array__Str_n1_5;


typedef struct Vec__DocEntry {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__DocEntry;


typedef struct priv___src_self_binder_til__DataPointer {
    Str base;
    Bool read_only;
} priv___src_self_binder_til__DataPointer;


typedef struct priv___src_self_binder_til__AuditedDecl {
    Str comments;
    Str line;
    Bool seen;
} priv___src_self_binder_til__AuditedDecl;


typedef struct Vec__priv___src_self_binder_til__DataPointer {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__priv___src_self_binder_til__DataPointer;


typedef struct Vec__priv___src_self_binder_til__AuditedDecl {
    TIL_OWN_PTR(U8) data;
    USize count;
    USize cap;
} Vec__priv___src_self_binder_til__AuditedDecl;


struct EditAction {
    U8 tag;
};

typedef struct ReplEditor {
    Bool interactive;
    Str hist_path;
    Bool persist;
    TIL_OWN_PTR(Vec__Str) history;
    Str prompt;
    Str line;
    USize cursor;
    USize view_start;
    USize hist_idx;
    Str draft;
    Bool searching;
    Str search_query;
    I64 search_idx;
    Str saved_line;
    USize saved_cursor;
} ReplEditor;


typedef struct AnsiDecoder {
    I64 state;
    Str params;
} AnsiDecoder;


typedef struct CliArgs {
    Str command;
    Str path;
    Str custom_bin;
    Str custom_c;
    Bool custom_c_set;
    Str target_str;
    Str backend;
    Bool backend_set;
    Str cc;
    Bool cc_set;
    Str cpu_profile;
    Bool cpu_set;
    USize opt_level;
    Bool opt_set;
    Str install_prefix;
    USize path_idx;
    Bool early_return;
    Bool asan;
    Bool prof;
    Bool force_rebuild;
    Str phase;
    Bool jni;
    I64 usize_bits;
    Bool check_unused_imports;
    TIL_OWN_PTR(Vec__Str) extra_modes;
} CliArgs;


typedef struct Mode {
    Bool needs_main;
    Bool decls_only;
    Str auto_import;
    Bool is_library;
    Bool is_pure;
    Bool run_tests;
    Bool debug_prints;
    Str targets;
    Str build_hint;
} Mode;


typedef struct FuncSig {
    FuncType func_type;
    Vec__Declaration params;
    Str return_type;
    Vec__Str throw_types;
    Str ext_symbol;
    I32 variadic_index;
    I32 kwargs_index;
    OwnType return_own_type;
    Bool return_shallow_explicit;
    Bool return_ref_mut;
    I32 return_origin_param;
} FuncSig;


typedef struct FunctionDef {
    FuncSig sig;
    Bool auto_generated;
    Bool typed_on_demand;
    Bool specialized_ref_result;
    Bool is_enum_variant_ctor;
    Bool noreturn;
    Vec__Declaration captures;
    Str closure_name;
    U64 ref_return_params;
    U64 ref_return_into_params;
    U64 ref_return_carried_params;
    Option__ref_Declaration namespace_decl;
    U64 deposit_matrix;
    U64 deposit_borrow_matrix;
} FunctionDef;


typedef struct EnumDef {
    TIL_OWN_PTR(Vec__Declaration) ns_decls;
    TIL_OWN_PTR(Map__Str_USize) ns_index;
    Vec__VariantDef variants;
    Str implements_name;
    Str tag_type;
} EnumDef;


typedef struct CaptureBlockData {
    Vec__Declaration captures;
    Str closure_name;
} CaptureBlockData;


struct NodeType {
    U8 tag;
    union {
        Literal Literal;
        IdentData Ident;
        Declaration Decl;
        AssignData Assign;
        FCallData FCall;
        FunctionDef FuncDef;
        StructDef StructDef;
        EnumDef EnumDef;
        FieldAccessData FieldAccess;
        FieldAssignData FieldAssign;
        ForInData ForIn;
        Str NamedArg;
        MatchData Match;
        CaseData Case;
        CaptureBlockData CaptureBlock;
        CaptureBlockData BodyValue;
        PrecomputedSequenceData PrecomputedSequence;
        void *_til_payload_align;
    } data;
};

typedef struct Expr {
    NodeType node_type;
    Vec__Expr children;
    U32 line;
    U32 col;
} Expr;


typedef struct Map__Str_USize {
    Vec__Str keys;
    Vec__USize values;
} Map__Str_USize;


typedef struct Map__Str_Tuple {
    Vec__Str keys;
    Vec__Tuple values;
} Map__Str_Tuple;


typedef struct Map__Str_TokenType {
    Vec__Str keys;
    Vec__TokenType values;
} Map__Str_TokenType;


typedef struct priv___src_self_parser_til__Parser {
    Vec__Token tokens;
    USize pos;
    Str path;
    Vec__Expr fn_sig_decls;
    Vec__Expr type_gen_decls;
    Set__Str type_gen_seen;
    Vec__Str active_type_params;
    Vec__Str generic_fn_params;
    Vec__Expr anon_decls;
    Map__Str_Str anon_cache;
    I64 anon_type_counter;
    Str pending_doc;
    I32 error_count;
    Str error_msg;
    U32 error_line;
    U32 error_col;
    Str error_detail;
    Str source;
    SymbolPool *symbols;
} priv___src_self_parser_til__Parser;


typedef struct Map__U64_U32 {
    Vec__U64 keys;
    Vec__U32 values;
} Map__U64_U32;


typedef struct TestErrorCase {
    Str path;
    U32 line;
    U32 col;
    U32 body_line;
    U32 body_col;
    U32 close_line;
    U32 close_col;
    Vec__TestErrorExpectation expected;
    Vec__SourceDiagnostic captured;
    Vec__Str captured_real_paths;
    Bool claimed_outside_body;
    Bool settled;
} TestErrorCase;


typedef struct ParameterEffects {
    Vec__ParameterPlace writes;
    Vec__ParameterPlace returned;
} ParameterEffects;


typedef struct TypeBinding {
    Str name;
    Type type;
    Bool is_mut;
    Bool is_priv;
    Str path;
    U32 line;
    U32 col;
    Bool is_param;
    OwnType own_type;
    Bool is_alias;
    Bool iface_payload_borrowed;
    Bool iface_borrow_explicit;
    Bool iface_can_move_to_any;
    Bool is_type_alias;
    Bool is_func_decl;
    Str alias_target;
    FuncType func_type;
    Bool is_builtin;
    Bool used;
    Bool written;
    Bool mut_explicit;
    Bool is_raw_alloc;
    Bool is_str_view;
    Str str_view_base;
    Str orig_name;
    Str dynvec_elem;
    Str declared_type_name;
    Vec__BorrowRoot borrow_roots;
    Bool is_external_global;
    Bool aliases_global_storage;
    Bool referent_mut;
    Bool ref_slot_explicit;
    Bool mutable_ref_return;
    Str ref_permission_problem;
    Bool checked_view;
} TypeBinding;


typedef struct TyperFuncState {
    Str current_top_func_name;
    Str typer_return_type_name;
    Str return_origin_name;
    I32 proc_calls_count;
    I32 proc_def_depth;
    I32 auto_gen_depth;
    Set__Str throw_used_local_names;
    Map__Str_Str lowering_param_types;
    Bool deferred_dependent_throw;
    Map__Str_Bool capture_permissions;
} TyperFuncState;


typedef struct ImportUnit {
    Str template_path;
    Str mode_str;
    Mode mode;
    TIL_OWN_PTR(Expr) ast;
    Str import_dir;
    Str import_lib_dir;
    Str mode_import;
    Str prelude_import;
    Str host_source;
    Vec__Expr directives;
    Bool native_bindings;
} ImportUnit;


typedef struct BuilderFuncScratch {
    Map__Str_Dynamic local_fn_sigs;
    Set__U32 body_refs;
    Set__U32 body_multi_decls;
    Set__U32 stack_locals;
    Set__U32 heap_locals;
    Map__U32_Str stack_local_types;
    Set__U32 stack_lit_str_locals;
    Bool force_heap_stack_lit_str_own;
    Bool own_arg_travels_by_slot;
    Set__U32 unsafe_to_hoist;
    Set__U32 ref_locals;
    Set__U32 ref_dyn_locals;
    Set__U32 ptr_locals;
    Set__U32 shadowed_params;
    I32 ctor_seq;
    Bool in_func_def;
    Bool in_main_func;
    Option__ref_Expr current_fdef;
} BuilderFuncScratch;


typedef struct InternedTypes {
    Vec__Dynamic simples;
    Vec__Dynamic prims;
    Map__Str_Dynamic structs;
    Map__Str_Dynamic enums;
    Map__Str_Dynamic customs;
    Map__Str_Dynamic funcsigs;
} InternedTypes;


typedef struct ForeignPlace {
    Vec__Str names;
    Vec__UPtr roots;
    TIL_OWN_PTR(U8) state;
} ForeignPlace;


typedef struct ComptimePreparation {
    Map__Str_Expr definitions;
    Vec__ComptimeDefinition saved;
    Set__Str ready;
    Set__Str active;
    Vec__Str globals;
} ComptimePreparation;


typedef struct StructLayout {
    USize total_size;
    USize align;
    Vec__FieldLayout fields;
    Bool is_interface;
} StructLayout;


typedef struct SymMap__TypeBinding {
    Vec__U32 keys;
    Vec__TypeBinding values;
    Vec__U32 slots;
} SymMap__TypeBinding;


typedef struct SymMap__Option__ref_mut_Expr {
    Vec__U32 keys;
    Vec__Option__ref_mut_Expr values;
    Vec__U32 slots;
} SymMap__Option__ref_mut_Expr;


typedef struct Map__Str_FFIEntryBox {
    Vec__Str keys;
    Vec__FFIEntryBox values;
} Map__Str_FFIEntryBox;


typedef struct Map__Str_ExprPtrBox {
    Vec__Str keys;
    Vec__ExprPtrBox values;
} Map__Str_ExprPtrBox;


typedef struct Map__Str_FFITypePtrBox {
    Vec__Str keys;
    Vec__FFITypePtrBox values;
} Map__Str_FFITypePtrBox;


typedef struct Map__Str_NativeCallableThunk {
    Vec__Str keys;
    Vec__NativeCallableThunk values;
} Map__Str_NativeCallableThunk;


typedef struct Map__Str_FuncSig {
    Vec__Str keys;
    Vec__FuncSig values;
} Map__Str_FuncSig;


typedef struct Map__UPtr_ForeignPlace {
    Vec__UPtr keys;
    Vec__ForeignPlace values;
} Map__UPtr_ForeignPlace;


typedef struct Map__Str_Mode {
    Vec__Str keys;
    Vec__Mode values;
} Map__Str_Mode;


typedef struct Map__Str_FuncType {
    Vec__Str keys;
    Vec__FuncType values;
} Map__Str_FuncType;


typedef struct Map__Str_ImportUnit {
    Vec__Str keys;
    Vec__ImportUnit values;
} Map__Str_ImportUnit;


typedef struct Map__Str_Vec__TypeInstanceArg {
    Vec__Str keys;
    Vec__Vec__TypeInstanceArg values;
} Map__Str_Vec__TypeInstanceArg;


typedef struct Map__Str_Vec__I64 {
    Vec__Str keys;
    Vec__Vec__I64 values;
} Map__Str_Vec__I64;


typedef struct Map__UPtr_RootBits {
    Vec__UPtr keys;
    Vec__RootBits values;
} Map__UPtr_RootBits;


typedef struct Map__UPtr_ParameterEffects {
    Vec__UPtr keys;
    Vec__ParameterEffects values;
} Map__UPtr_ParameterEffects;


typedef struct Map__Str_Type {
    Vec__Str keys;
    Vec__Type values;
} Map__Str_Type;


typedef struct Map__Str_StructLayout {
    Vec__Str keys;
    Vec__StructLayout values;
} Map__Str_StructLayout;


typedef struct Map__Str_GenericFuncSource {
    Vec__Str keys;
    Vec__GenericFuncSource values;
} Map__Str_GenericFuncSource;


typedef struct FactIndex {
    SymMap__TypeBinding *bindings;
    SymbolPool *symbols;
    Map__Str_USize idx;
    U64 filt;
} FactIndex;


typedef struct DepositAcc {
    U64 m;
    U64 borrowed;
    U64 retained;
    U64 retain_mask;
    RootBits global;
    Vec__Str locals;
    Set__Str global_aliases;
    Map__Str_RootBits fixed_storage;
} DepositAcc;


typedef struct priv___src_self_typer_til__CoverageNode {
    Bool fully_covered;
    Vec__Str sub_names;
    Vec__priv___src_self_typer_til__CoverageNode sub_nodes;
} priv___src_self_typer_til__CoverageNode;


typedef struct Map__Str_priv___src_self_typer_til__ParameterPlaces {
    Vec__Str keys;
    Vec__priv___src_self_typer_til__ParameterPlaces values;
} Map__Str_priv___src_self_typer_til__ParameterPlaces;


typedef struct priv___src_self_garbager_til__GcFlowTable {
    Vec__USize columns;
    Vec__I64 positions;
    Vec__U8 states;
} priv___src_self_garbager_til__GcFlowTable;


typedef struct priv___src_self_garbager_til__GcAssignVerdicts {
    Set__UPtr consumed;
    Bool mixed;
    UPtr mixed_key;
    U32 mixed_line;
    U32 mixed_col;
} priv___src_self_garbager_til__GcAssignVerdicts;


typedef struct priv___src_self_garbager_til__ReferenceLoans {
    Map__Str_Vec__Str sources;
    Set__Str references;
    Vec__priv___src_self_garbager_til__ReferenceNameChange name_changes;
    USize next;
} priv___src_self_garbager_til__ReferenceLoans;


typedef struct Map__Str_priv___src_self_scavenger_til__DeclRef {
    Vec__Str keys;
    Vec__priv___src_self_scavenger_til__DeclRef values;
} Map__Str_priv___src_self_scavenger_til__DeclRef;


typedef struct Map__Str_Set__Str {
    Vec__Str keys;
    Vec__Set__Str values;
} Map__Str_Set__Str;


typedef struct priv___src_self_codegen_c_codegen_til__CHelpers {
    Vec__priv___src_self_codegen_c_codegen_til__DynCallInfo calls;
    Vec__Str has_methods;
    Vec__priv___src_self_codegen_c_codegen_til__CollectionInfo collections;
} priv___src_self_codegen_c_codegen_til__CHelpers;


typedef struct Map__UPtr_priv___src_self_codegen_c_codegen_til__BuilderFuncSites {
    Vec__UPtr keys;
    Vec__priv___src_self_codegen_c_codegen_til__BuilderFuncSites values;
} Map__UPtr_priv___src_self_codegen_c_codegen_til__BuilderFuncSites;


typedef struct Map__UPtr_priv___src_self_codegen_mlir_codegen_til__MlirCallable {
    Vec__UPtr keys;
    Vec__priv___src_self_codegen_mlir_codegen_til__MlirCallable values;
} Map__UPtr_priv___src_self_codegen_mlir_codegen_til__MlirCallable;


typedef struct Map__Str_priv___src_self_codegen_mlir_codegen_til__MlirBinding {
    Vec__Str keys;
    Vec__priv___src_self_codegen_mlir_codegen_til__MlirBinding values;
} Map__Str_priv___src_self_codegen_mlir_codegen_til__MlirBinding;


typedef struct Map__Str_priv___src_self_codegen_mlir_codegen_til__MlirLlvmAbi {
    Vec__Str keys;
    Vec__priv___src_self_codegen_mlir_codegen_til__MlirLlvmAbi values;
} Map__Str_priv___src_self_codegen_mlir_codegen_til__MlirLlvmAbi;


typedef struct priv___src_self_codegen_fasm_codegen_til__FasmState {
    priv___src_self_codegen_fasm_codegen_til__FasmProgram *program;
    Str text;
    USize slots;
    USize labels;
    Map__Str_Str values;
    Map__Str_Type value_types;
    Set__Str addresses;
    Set__Str pointers;
    Set__Str boxes;
    Set__Str no_free;
    Set__Str references;
    Set__Str parameters;
    Map__Str_Str signatures;
    Type return_type;
    Bool return_ref;
    Str return_buffer;
    Str outer_parameter;
    Str outer_heap;
    Str interface_name;
    Str data;
    Str prefix;
    USize literals;
    Str break_label;
    Str continue_label;
} priv___src_self_codegen_fasm_codegen_til__FasmState;


typedef struct Map__Str_priv___src_self_codegen_fasm_codegen_til__FasmDefinition {
    Vec__Str keys;
    Vec__priv___src_self_codegen_fasm_codegen_til__FasmDefinition values;
} Map__Str_priv___src_self_codegen_fasm_codegen_til__FasmDefinition;


typedef struct Map__Str_priv___src_self_codegen_fasm_codegen_til__FasmGlobal {
    Vec__Str keys;
    Vec__priv___src_self_codegen_fasm_codegen_til__FasmGlobal values;
} Map__Str_priv___src_self_codegen_fasm_codegen_til__FasmGlobal;


typedef struct Map__Str_Map__Str_Bool {
    Vec__Str keys;
    Vec__Map__Str_Bool values;
} Map__Str_Map__Str_Bool;


typedef struct Map__Str_Set__USize {
    Vec__Str keys;
    Vec__Set__USize values;
} Map__Str_Set__USize;


typedef struct priv___src_self_codegen_theme_codegen_til__ThemeSpec {
    Str name;
    Str header;
    Str description;
    Str source_theme;
    Str source_package;
    Str source_url;
    Str source_license;
    Str palette_note;
    Str palette_footer;
    Str constant_face_note;
    Str type_face_note;
    Vec__priv___src_self_codegen_theme_codegen_til__ThemeColorSpec colors;
} priv___src_self_codegen_theme_codegen_til__ThemeSpec;


typedef struct HeapBinding {
    U8 *ptr;
    U8 *til_type_p;
    OwnType own_type;
    Context *ctx;
    Bool is_local;
    Bool is_borrowed;
    Bool is_erased_dynamic;
    Bool is_static_callable;
    Bool moved_out;
    Bool is_raw_alloc;
    Bool payload_released;
    Bool is_ref_binding;
    Option__priv___src_self_interpreter_til__ExternalRefSlot ext_slot;
    Bool ext_target_layout;
    UPtr foreign_root;
} HeapBinding;


typedef struct InterpSession {
    Option__Scope global;
    Bool core_evaluated;
    USize user_argc;
    Vec__priv___src_self_interpreter_til__DynPtrBox retained_programs;
    Bool is_repl;
    Bool capture_output;
    Set__Str evaluated_units;
    Option__priv___src_self_interpreter_til__InterpSharedI64 shared_i64_storage;
} InterpSession;


typedef struct TilVmCallback {
    Option__ref_mut_InterpSession session;
    TIL_OWN_PTR(U8) callable;
} TilVmCallback;


typedef struct priv___src_self_interpreter_til__NativeGuestCallable {
    Context *context;
    FuncSig signature;
    TIL_OWN_PTR(U8) callable;
    Bool library_abi;
    Bool borrowed_callable;
    USize active;
    Bool retired;
} priv___src_self_interpreter_til__NativeGuestCallable;


typedef struct priv___src_self_interpreter_til__NativeImportedCallable {
    U64 magic;
    Expr *func_def;
    Context *context;
    Str name;
    FuncSig signature;
    UPtr native_address;
    Bool borrowed;
    USize active;
    Bool retired;
} priv___src_self_interpreter_til__NativeImportedCallable;


typedef struct Map__Str_HeapBinding {
    Vec__Str keys;
    Vec__HeapBinding values;
} Map__Str_HeapBinding;


typedef struct DocCatalog {
    Vec__DocEntry entries;
    Str support_dir;
} DocCatalog;


typedef struct Map__Str_priv___src_self_binder_til__DataPointer {
    Vec__Str keys;
    Vec__priv___src_self_binder_til__DataPointer values;
} Map__Str_priv___src_self_binder_til__DataPointer;


typedef struct Map__Str_priv___src_self_binder_til__AuditedDecl {
    Vec__Str keys;
    Vec__priv___src_self_binder_til__AuditedDecl values;
} Map__Str_priv___src_self_binder_til__AuditedDecl;


typedef struct KwargsMap {
    Map__Str_Tuple items;
} KwargsMap;


typedef struct SymbolPool {
    Vec__Str names;
    Vec__Vec__Str retired_names;
    Vec__U32 buckets;
    Map__U64_U32 interface_tags;
    U32 next;
} SymbolPool;


typedef struct TypeScope {
    SymMap__TypeBinding bindings;
    Str target_usize_pname;
    Str target_uptr_pname;
    SymMap__Dynamic func_defs;
    SymMap__Option__ref_mut_Expr struct_defs;
    Option__ref_mut_TypeScope parent;
    Bool is_func_root;
    Str current_type_name;
    TyperFuncState typer_func;
} TypeScope;


typedef struct FfiState {
    Map__Str_Dynamic dispatch_map;
    Bool dispatch_inited;
    Map__Str_FFIEntryBox entries;
    Bool entries_inited;
    Bool loaded;
    Map__Str_ExprPtrBox struct_defs;
    Map__Str_FFITypePtrBox type_cache;
    Bool type_cache_inited;
    Map__Str_NativeCallableThunk callable_thunks;
    Map__Str_FuncSig callable_signatures;
    Map__Str_Str failed_links;
} FfiState;


typedef struct EvalState {
    Bool has_return;
    Bool has_break;
    Bool has_continue;
    void * *return_value;
    U8 *return_source_type_p;
    Bool interp_ret_is_ref;
    void * *interp_ret_dest;
    Option__ref_Str interp_ret_type;
    OwnType interp_ret_own_type;
    Bool interp_cstr_arg;
    Bool interp_callable_arg_borrow;
    Bool constfold_active;
    Bool constfold_no_state_writes;
    Bool size_observed;
    Set__Str ns_size_dependent;
    Bool generator_condition;
    Bool eval_aborted;
    Bool repl_session;
    Bool embedded;
    Option__ref_mut_Scope callback_global;
    Option__I64 exit_status;
    SourceDiagnostic failure_site;
    Str guest_output;
    Map__UPtr_Str function_paths;
    Bool capture_output;
    Vec__InterpOutputEvent output;
    Option__Scope ns_fields;
    Map__UPtr_ForeignPlace foreign_places;
    TIL_OWN_PTR(U8) foreign_cleanup_dirty;
    Str cached_str_name;
} EvalState;


typedef struct Context {
    Mode mode;
    Str path;
    Bool collect_diagnostics;
    Vec__SourceDiagnostic diagnostics;
    Vec__SourceDiagnostic deferred_errors;
    Vec__TestErrorCase test_errors;
    I64 test_error_claimed_case;
    I32 test_error_pending_claims;
    Map__Str_Mode path_modes;
    Map__Str_Mode mode_registry;
    EvalHeap eval_heap;
    Str target_usize_pname;
    Str target_uptr_pname;
    USize target_usize_bytes;
    USize target_simd_bits;
    Bool target_cptr32;
    Set__Str comptime_requests;
    Option__ComptimePreparation comptime_preparation;
    USize target_scalar64_align;
    I64 anon_type_counter;
    Bool compile_mode;
    Map__Str_FuncType constfolder_foldables;
    Option__Scope constfolder_known;
    Set__Str constfolder_assigned;
    USize precomputed_sequence_counter;
    EvalState eval;
    Map__Str_ImportUnit imported;
    Str import_cwd;
    Str import_support_dir;
    Bool check_unused_imports;
    Set__Str import_use_edges;
    Set__Str imports_init_seed_done;
    Set__Str imports_init_active;
    Set__Str imports_init_done;
    Set__Str imports_typer_methods_done;
    Set__Str imports_typer_fields_done;
    Set__Str imports_typer_decls_done;
    Set__Str imports_typer_bodies_done;
    Bool infer_struct_fields_only;
    Set__Str type_gen_synths;
    Map__Str_Vec__TypeInstanceArg type_instance_args;
    Map__Str_Vec__I64 type_instance_integers;
    Map__Str_Expr generic_funcs;
    Map__UPtr_RootBits global_borrow_escapes;
    Map__UPtr_ParameterEffects parameter_effects;
    Set__Str global_escape_names;
    Map__Str_Type global_escape_types;
    Set__Str generic_func_synths;
    Set__Str generic_func_synth_names;
    Map__Str_Expr generic_type_deps;
    TIL_OWN_PTR(Expr) generic_pending;
    TIL_OWN_PTR(Expr) func_gen_twins;
    Str generic_expected_type;
    void * *generic_expected_for;
    TypeScope scope;
    Bool is_repl;
    Str repl_path;
    U32 repl_preamble;
    Vec__ReplTurn repl_turns;
    Map__Str_StructLayout struct_layouts;
    Str closure_emit_env;
    Set__U32 closure_emit_captures;
    Set__U32 funcsig_names;
    Set__U32 closure_value_names;
    Set__U32 script_globals;
    Set__U32 ref_globals;
    Set__U32 builder_global_mentions;
    Vec__Str throw_type_registry;
    Map__Str_Vec__Str throws_global;
    I64 bang_counter;
    I32 hoist_counter;
    I32 va_counter;
    I32 kw_counter;
    I32 coll_counter;
    Str synth_owner;
    Map__Str_I64 synth_symbol_seq;
    I64 lazy_stmt_temp_counter;
    I32 errors;
    Map__Str_Vec__Str priv_ref_edges;
    BuilderFuncScratch builder_func;
    HashMap__Str_Str builder_str_lit_symbols;
    Vec__Str builder_str_lit_values;
    HashMap__Str_Str builder_str_lit_ident_symbols;
    HashMap__Str_USize builder_str_lit_counts;
    HashMap__Str_Str builder_str_lit_ident_contents;
    Vec__Str builder_str_lit_members;
    HashMap__Str_USize builder_str_lit_member_seq;
    Set__Str builder_reflect_inventory;
    Set__Str builder_dyn_fn_targets;
    Set__Str builder_typed_dyn_fn_sigs;
    Bool builder_typed_dyn_fn_casts;
    Set__Str builder_ns_member_sites;
    Set__Str builder_collection_elem_types;
    Set__Str builder_used_ctypes;
    Set__Str builder_omitted_core_funcs;
    Set__Str builder_forward_declared;
    Map__Str_Bool builder_free_only_delete;
    Bool builder_static_ok;
    Bool param_value_abi_ok;
    Bool builder_keep_all_exports;
    Str builder_lib_c_prefix;
    Vec__Str builder_lib_c_names;
    Str builder_runtime_c_prefix;
    Set__Str builder_runtime_c_names;
    Str builder_core_c_prefix;
    Map__Str_Str builder_core_c_names;
    Bool builder_emitting_shared_core;
    Bool builder_public_header;
    Bool builder_lit_guard_used;
    Bool builder_cstr_used;
    Bool builder_closure_rt_used;
    Bool builder_prog_closed_world;
    Map__Str_Dynamic interp_type_defs;
    InternedTypes interned_types;
    FfiState ffi;
    Map__Str_Expr type_gen_binding_sources;
    Map__Str_Str builder_external_globals;
    Map__Str_Str builder_ext_func_symbols;
    SymbolPool symbols;
} Context;


typedef struct GenericSources {
    Map__Str_Dynamic defs;
    Map__Str_GenericFuncSource sources;
    Bool late;
} GenericSources;


typedef struct LoadedProgram {
    TIL_OWN_PTR(Vec__ProgramUnit) core_units;
    TIL_OWN_PTR(Vec__ProgramUnit) units;
    Vec__Str mode_files;
    Target target;
    TargetCpu cpu;
    USize opt_level;
    Mode cur_mode;
    Context ctx;
    Bool skip_core;
    Str mode_str;
    Str path;
    Str ext_c_path;
    Vec__Str link_args;
    Vec__Str include_dirs;
    Vec__TargetLink target_links;
    Str macos_frameworks;
    Str link_c_paths;
    Str compiler_revision;
    Bool force_rebuild;
    Str translation_stamp;
    Str executable_stamp;
    Bool asan_build;
    Bool jni_build;
    Bool mlir_runtime;
    Bool mlir_needs_core;
    Bool run_tests;
    I32 load_errors;
    I64 usize_override_bits;
    Bool cptr32;
} LoadedProgram;


typedef struct priv___src_self_codegen_mlir_codegen_til__MlirState {
    Str text;
    Str allocations;
    Str globals;
    Str symbol_prefix;
    Map__Str_Str externals;
    USize next;
    USize next_block;
    Bool terminated;
    Str break_label;
    Str continue_label;
    Bool has_break;
    Map__Str_priv___src_self_codegen_mlir_codegen_til__MlirBinding values;
    Map__Str_priv___src_self_codegen_mlir_codegen_til__MlirBinding storage;
    Map__UPtr_priv___src_self_codegen_mlir_codegen_til__MlirCallable functions;
    Str error_parameter;
    Bool error_known_clear;
    USize error_version;
    Set__Str clear_conditions;
    Set__Str set_conditions;
    Bool return_borrow;
    Map__Str_U64 integers;
    Map__Str_Bool booleans;
} priv___src_self_codegen_mlir_codegen_til__MlirState;


typedef struct priv___src_self_codegen_fasm_codegen_til__FasmProgram {
    Map__Str_priv___src_self_codegen_fasm_codegen_til__FasmDefinition definitions;
    Map__Str_Str labels;
    Vec__Str pending;
    Set__Str source_names;
    Map__Str_priv___src_self_codegen_fasm_codegen_til__FasmGlobal globals;
    Str global_data;
    Str callable_data;
} priv___src_self_codegen_fasm_codegen_til__FasmProgram;


typedef struct priv___src_self_codegen_holyc_codegen_til__HolyCEmitState {
    Set__Str user_functions;
    Map__Str_Str user_return_types;
    Set__Str ref_return_functions;
    Map__Str_Set__USize user_ref_params;
    Set__Str str_return_functions;
    Set__Str struct_names;
    Map__Str_Str enum_types;
    Set__Str payload_enum_names;
    Map__Str_Str niche_ref_types;
    Map__Str_Str collection_elements;
    Set__Str vec_names;
    Map__Str_Str sized_array_lengths;
    Map__Str_Str set_elements;
    Map__Str_Str map_keys;
    Map__Str_Str map_values;
    Map__Str_Str map_key_vecs;
    Map__Str_Str map_value_vecs;
    Map__Str_Map__Str_Bool needed_methods;
    Str method_prototypes;
    Str method_definitions;
    Str usize_ctype;
    USize switch_id;
    USize temp_id;
    Bool needs_i64_div;
    Bool needs_i64_mod;
    Bool needs_u64_div;
    Bool needs_u64_mod;
    Bool needs_integer_shift;
    Bool needs_panic_parts;
    Set__Str funcsig_names;
    Map__Str_FuncSig callable_sigs;
    Set__Str needed_call_sigs;
    Set__Str needed_function_values;
    Str closure_definitions;
    Str closure_prototypes;
    Str closure_classes;
    Set__Str emitted_closures;
    Set__Str reflection_uses;
    Map__Str_Set__Str dyn_targets;
    Map__Str_Set__Str dyn_target_sigs;
    Set__Str dyn_lookup_sigs;
    Str dyn_prototypes;
    Str dyn_definitions;
    Str dyn_initializers;
    Str extra_function_prototypes;
    Str extra_function_definitions;
    Set__Str boxed_types;
    Set__Str enum_literal_names;
    Map__Str_Str inline_call_sigs;
    Map__Str_Set__USize inline_cleanup;
    Set__Str inline_indirect;
    priv___src_self_codegen_holyc_codegen_til__HolyCLocalState global_locals;
    Set__Str source_functions;
    Map__Str_Str namespace_fields;
    Str namespace_prototypes;
    Str namespace_initializers;
    Bool needs_take_word;
    Bool gui_enabled;
} priv___src_self_codegen_holyc_codegen_til__HolyCEmitState;


typedef struct Scope {
    Map__Str_HeapBinding heap_bindings;
    Map__Str_Str heap_aliases;
    Option__ref_mut_Scope parent;
    Bool is_call_scope;
} Scope;


typedef struct priv___src_self_binder_til__BinderState {
    Str alias_to_primitive;
    Str alias_to_dynamic;
    Set__Str const_aliases;
    Map__Str_priv___src_self_binder_til__DataPointer data_pointers;
} priv___src_self_binder_til__BinderState;


Str Str_clone(Str * val);

extern USize CAP_LIT;
extern USize CAP_VIEW;

