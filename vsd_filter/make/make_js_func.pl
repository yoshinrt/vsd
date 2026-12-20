#!/usr/bin/perl -w

$ENV{'PATH'} = "$ENV{'HOME'}/bin:" . $ENV{'PATH'};

$OutputFile = $ARGV[0];

open(fpOut, "> $OutputFile");

$GlobalBind = '';

print fpOut << "-----";
\xEF\xBB\xBF/*****************************************************************************
	
	VSD -- vehicle data logger system  Copyright(C) by DDS
	
	ScriptIF.cpp - C<-->JavaScript interface
	
*****************************************************************************/
#include "StdAfx.h"

#include "CVsdFilter.h"
#include "CScript.h"
#include "CVsdImage.h"
#include "CVsdFile.h"
#include "CVsdFont.h"

void CScript::RegisterJsClass(){
-----

### CVsdFilter ###############################################################

MakeJsIF({
	Class		=> 'CVsdFilter',
	JsClass		=> '__VSD_System__',
	noDefaultConstructor	=> 1,
	files		=> ["CVsdFilter.h", "CVsdImage.h"],
});

### CVsdImage ################################################################

MakeJsIF({
	Class		=> 'CVsdImage',
});

### CVsdFont #################################################################

MakeJsIF({
	Class		=> 'CVsdFont',
});

### CVsdFile #################################################################

MakeJsIF({
	Class		=> 'CVsdFile',
});

### CHttpClient ##############################################################

MakeJsIF({
	Class		=> 'CHttpClient',
});

### Global ###################################################################

MakeJsIF({
	Class		=> 'CScript',
	JsClass		=> '__VSD_CScript__',
	noDefaultConstructor	=> 1,
});

##############################################################################

sub MakeJsIF {
	my($param) = @_;
	
	$param->{NewObject} = << "-----" if(!defined($param->{NewObject}));
		$param->{Class} *pC_obj = new $param->{Class}();
-----
	
	$param->{bGlobal}		= $param->{Class} eq 'CScript' ? 1 : 0;
	$param->{noDefaultConstructor}	= 0 if(!defined($param->{noDefaultConstructor}));
	
	if(!defined($param->{JsClass})){
		$param->{JsClass}	= $param->{Class};
		$param->{JsClass}	=~ s/^CVsd//;
		$param->{JsClass}	=~ s/^C//;
	}
	
	if(!defined($param->{files})){
		$param->{files} = [$param->{Class} . ".h"];
	}
	
	$ind0 = "\t";
	$ind1 = "\t$ind0";
	$ind2 = "\t$ind1";
	$ind3 = "\t$ind2";
	
	print(fpOut << "-----");
	
	//////////////////////////////////////////////////////////////////////////
	// $param->{JsClass}
	
-----
	
	print(fpOut << "-----");
	qjsb::ClassDef<$param->{Class}>(m_JsContext, "$param->{JsClass}")
-----
	
	$baseClass = 0;
	
	for $file (@{$param->{files}}){
		open(fpIn,	"< $file");
		while(<fpIn>){
			if(/!js_func\b/ || /!js_global\b/){
				
				$bGlobal = /!js_global\b/;
				
				# 関数名
				/(\S+)\s+\*?([\w_][\w_\d]*)\s*\(/;
				($RetType, $FuncName) = ($1, $2);
				
				$ArgNum = 0;
				$ArgMin = 0;
				@Args = ();
				$Defs = '';
				
				$Line = $_;
				
				# 引数，); まで読み込む
				if($Line !~ /\)(?:\s*=\s*0\s*)?;/){
					while(<fpIn>){
						$Line .= $_;
						last if($Line =~ /\)(?:\s*=\s*0\s*)?;/);
					}
				}
				
				$_ = $Line;
				s/[\x0D]//g;
				s/\bconst\b//g;
				s/^.*?\([^\)]*?\n// || s/^.*?\(//;
				s/[\n\s]*\).*$//s;
				s/,\s*/\n/g;
				s#\n\s*//# //#g;
				s/(\w) &/$1& /g;
				
				@Line = split(/\n/, $_);
				
				foreach $_ (@Line){
					/(\S+)/;	# 型
					$Type = $1;
					
					$Default = /!default:(\S+)/ ? $1 : undef;
					
					if($Type =~ /^(CVsd(\w+))&/){
						($class, $jsClass) = ($1, $2);
						
#-----
					$Defs .= << "-----";
			auto* arg$ArgNum = qjsb::from_js<$class*>(ctx, argv[$ArgNum]);
			if (arg$ArgNum == nullptr) JsTypeError("argument $ArgNum must be $jsClass object");
-----
						
						$Args[$ArgNum] = "*arg$ArgNum";
					}
					
					elsif($Type eq 'char'){
						# string 型
						$Args[$ArgNum] = "qjsb::from_js<std::string>(ctx, argv[$ArgNum]).c_str()";
					}
					
					elsif($Type =~ /^LPC?WSTR$/){
						# WCHAR string 型
						$Args[$ArgNum] = "Utf8ToWide(qjsb::from_js<std::string>(ctx, argv[$ArgNum])).c_str()";
					}
					
					elsif($Type =~ /std::string&/){
						# std::string 型
						$Args[$ArgNum] = "qjsb::from_js<std::string>(ctx, argv[$ArgNum])";
					}
					
					elsif($Type =~ /std::string/){
						# std::string 型
						$Args[$ArgNum] = "★const std::string& に変えるべき";
						#$Args[$ArgNum] = "std::move(qjsb::from_js<std::string>(ctx, argv[$ArgNum]))";
					}
					
					elsif($Type eq 'double'){
						$Args[$ArgNum] = "qjsb::from_js<double>(ctx, argv[$ArgNum])";
					}
					
					elsif($Type eq 'int' || $Type eq 'UINT'){
						# int/UINT 型
						$Args[$ArgNum] = "qjsb::from_js<int>(ctx, argv[$ArgNum])";
					}
					
					elsif($Type eq 'CPixel'){
						# (・∀・)ラヴィ!!
						$Args[$ArgNum] = "CPixel(qjsb::from_js<int>(ctx, argv[$ArgNum]))";
					}
					
					elsif($Type eq 'void'){
						next;
					}
					
					else{
						$Args[$ArgNum] = "???? --> $Type";
					}
					
					if(defined($Default)){
						$Args[$ArgNum] = "argc <= $ArgNum ? $Default : $Args[$ArgNum]";
					}else{
						++$ArgMin;
					}
					
					++$ArgNum;
				}
				
				$Args = join(",\n${ind3}", @Args);
				$Args = "\n${ind3}$Args\n${ind2}" if($Args ne '');
				
				$Len = $ArgMin == $ArgNum ?
					"argc == $ArgNum" :
					"$ArgMin <= argc && argc <= $ArgNum";
				
				$Defs =~ s/^\t+//;
				
				# 返り値
				if($RetType eq 'void'){
					$PreRet		= '';
					$PostRet	= '; return JS_UNDEFINED;';
				}
				
				elsif(
					$RetType eq 'int' || $RetType eq 'UINT' || $RetType eq 'double' ||
					$RetType eq 'std::string'
				){
					$PreRet		= 'return qjsb::to_js(ctx, ';
					$PostRet	= ');';
				}
				
				elsif($RetType eq 'char'){
					$PreRet		= 'return qjsb::to_js(ctx, std::string(';
					$PostRet	= '));';
				}
				
				else{
					$PreRet		= '???';
					$PostRet	= " unknown type:$RetType	= ";
				}
				if($bGlobal){
#-----
				$GlobalBind .= << "-----";
	m_JsContext.bindFunctionRaw("$FuncName", [](JSContext* ctx, JSValueConst, int argc, JSValueConst* argv) -> JSValue {
		if(!($Len)) JsErrorNumOfArg();
		$Defs
		${PreRet}CScript::$FuncName($Args)${PostRet}
	});
-----
				}else{
#-----
				print(fpOut << "-----");
		.method("$FuncName", [](JSContext* ctx, $param->{Class}* self, int argc, JSValueConst* argv) -> JSValue {
			if(!($Len)) JsErrorNumOfArg();
			$Defs
			${PreRet}self->$FuncName($Args)${PostRet}
		})
-----
				
				}
			}
			elsif(/!js_(?:var|const):(\w+)/){
				$JSvar = $1;
				
				s/\b(const)\b/ /g;
				s/[\x0D\x0A]//g;
				s/\s*[{=;].*//;
				s/\(\s*void\s*\)/()/;
				s/^\s+//g;
				/(\S+)$/;
				
				/(.+)\s(\w+)\s*(\(\))?$/;
				($type, $var, $func) = ($1, $2, $3);
				$func = '' if(!defined $func);
				
				if(
					$type =~ /int|UINT|double|std::string/ &&
					$func
				){
					# property get 関数を直接指定
					print(fpOut "${ind1}.property(\"$JSvar\", \&$param->{Class}::$var)\n");
				}else{
					# ラムダでリード
					print(fpOut "${ind1}.property(\"$JSvar\", [](const $param->{Class}* self){return self->$var$func;})\n");
				}
			}
			
			elsif(/!(js_constructor|js_bind)\b/){
				
				# 基本クラスの constructor は無視
				if(!($1 eq 'js_constructor' && $baseClass)){
					
					$param->{noDefaultConstructor} = 1 if($1 eq 'js_constructor');
					
					while(<fpIn>){
						last if(m#\*/#);
						s/\r//g;
						print(fpOut);
					}
				}
			}
		}
		close(fpIn);
		$baseClass = 1;
	}
	
	print(fpOut "${ind1}.constructor<>()\n") if(!$param->{noDefaultConstructor});
	print(fpOut "${ind1}.endClass();\n")
}

print(fpOut $GlobalBind);
print(fpOut "}\n");
