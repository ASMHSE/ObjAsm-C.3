;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 16:42:51
;(C) G. Friedrich April 2024
;Source file: z:\tmp\run\old\ce\header\10.0.22000.0\um\sapi53.h
;             Created on (UTC) 11/09/2021 17:32:06
;             Last modified on (UTC) 11/09/2021 17:32:06

ifndef __REQUIRED_RPCNDR_H_VERSION__
  ifndef __REQUIRED_RPCNDR_H_VERSION__
  __REQUIRED_RPCNDR_H_VERSION__ equ 500
  endif
endif
ifndef __REQUIRED_RPCSAL_H_VERSION__
  ifndef __REQUIRED_RPCSAL_H_VERSION__
  __REQUIRED_RPCSAL_H_VERSION__ equ 100
  endif
endif
include rpc.inc
include rpcndr.inc
ifndef __RPCNDR_H_VERSION__
  .err <this stub requires an updated version of < rpcndr.h >>
endif
ifndef COM_NO_WINDOWS_H
  include windows.inc
  include ole2.inc
endif
ifndef __sapi53_h__
  __sapi53_h__ equ <>
  ifndef DECLSPEC_XFGVIRT
    ;[...]
    DECLSPEC_XFGVIRT macro base, func
      exitm <>
    endm
  endif
  ifndef __ISpNotifySource_FWD_DEFINED__
    ifndef __ISpNotifySource_FWD_DEFINED__
    __ISpNotifySource_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpNotifySink_FWD_DEFINED__
    ifndef __ISpNotifySink_FWD_DEFINED__
    __ISpNotifySink_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpNotifyTranslator_FWD_DEFINED__
    ifndef __ISpNotifyTranslator_FWD_DEFINED__
    __ISpNotifyTranslator_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpDataKey_FWD_DEFINED__
    ifndef __ISpDataKey_FWD_DEFINED__
    __ISpDataKey_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpRegDataKey_FWD_DEFINED__
    ifndef __ISpRegDataKey_FWD_DEFINED__
    __ISpRegDataKey_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpObjectTokenCategory_FWD_DEFINED__
    ifndef __ISpObjectTokenCategory_FWD_DEFINED__
    __ISpObjectTokenCategory_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpObjectToken_FWD_DEFINED__
    ifndef __ISpObjectToken_FWD_DEFINED__
    __ISpObjectToken_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpObjectTokenInit_FWD_DEFINED__
    ifndef __ISpObjectTokenInit_FWD_DEFINED__
    __ISpObjectTokenInit_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IEnumSpObjectTokens_FWD_DEFINED__
    ifndef __IEnumSpObjectTokens_FWD_DEFINED__
    __IEnumSpObjectTokens_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpObjectWithToken_FWD_DEFINED__
    ifndef __ISpObjectWithToken_FWD_DEFINED__
    __ISpObjectWithToken_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpResourceManager_FWD_DEFINED__
    ifndef __ISpResourceManager_FWD_DEFINED__
    __ISpResourceManager_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpEventSource_FWD_DEFINED__
    ifndef __ISpEventSource_FWD_DEFINED__
    __ISpEventSource_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpEventSource2_FWD_DEFINED__
    ifndef __ISpEventSource2_FWD_DEFINED__
    __ISpEventSource2_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpEventSink_FWD_DEFINED__
    ifndef __ISpEventSink_FWD_DEFINED__
    __ISpEventSink_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpStreamFormat_FWD_DEFINED__
    ifndef __ISpStreamFormat_FWD_DEFINED__
    __ISpStreamFormat_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpStream_FWD_DEFINED__
    ifndef __ISpStream_FWD_DEFINED__
    __ISpStream_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpStreamFormatConverter_FWD_DEFINED__
    ifndef __ISpStreamFormatConverter_FWD_DEFINED__
    __ISpStreamFormatConverter_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpAudio_FWD_DEFINED__
    ifndef __ISpAudio_FWD_DEFINED__
    __ISpAudio_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpMMSysAudio_FWD_DEFINED__
    ifndef __ISpMMSysAudio_FWD_DEFINED__
    __ISpMMSysAudio_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpTranscript_FWD_DEFINED__
    ifndef __ISpTranscript_FWD_DEFINED__
    __ISpTranscript_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpLexicon_FWD_DEFINED__
    ifndef __ISpLexicon_FWD_DEFINED__
    __ISpLexicon_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpContainerLexicon_FWD_DEFINED__
    ifndef __ISpContainerLexicon_FWD_DEFINED__
    __ISpContainerLexicon_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpShortcut_FWD_DEFINED__
    ifndef __ISpShortcut_FWD_DEFINED__
    __ISpShortcut_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpPhoneConverter_FWD_DEFINED__
    ifndef __ISpPhoneConverter_FWD_DEFINED__
    __ISpPhoneConverter_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpPhoneticAlphabetConverter_FWD_DEFINED__
    ifndef __ISpPhoneticAlphabetConverter_FWD_DEFINED__
    __ISpPhoneticAlphabetConverter_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpPhoneticAlphabetSelection_FWD_DEFINED__
    ifndef __ISpPhoneticAlphabetSelection_FWD_DEFINED__
    __ISpPhoneticAlphabetSelection_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpVoice_FWD_DEFINED__
    ifndef __ISpVoice_FWD_DEFINED__
    __ISpVoice_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpPhrase_FWD_DEFINED__
    ifndef __ISpPhrase_FWD_DEFINED__
    __ISpPhrase_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpPhraseAlt_FWD_DEFINED__
    ifndef __ISpPhraseAlt_FWD_DEFINED__
    __ISpPhraseAlt_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpPhrase2_FWD_DEFINED__
    ifndef __ISpPhrase2_FWD_DEFINED__
    __ISpPhrase2_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpRecoResult_FWD_DEFINED__
    ifndef __ISpRecoResult_FWD_DEFINED__
    __ISpRecoResult_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpRecoResult2_FWD_DEFINED__
    ifndef __ISpRecoResult2_FWD_DEFINED__
    __ISpRecoResult2_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpXMLRecoResult_FWD_DEFINED__
    ifndef __ISpXMLRecoResult_FWD_DEFINED__
    __ISpXMLRecoResult_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpGrammarBuilder_FWD_DEFINED__
    ifndef __ISpGrammarBuilder_FWD_DEFINED__
    __ISpGrammarBuilder_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpRecoGrammar_FWD_DEFINED__
    ifndef __ISpRecoGrammar_FWD_DEFINED__
    __ISpRecoGrammar_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpGrammarBuilder2_FWD_DEFINED__
    ifndef __ISpGrammarBuilder2_FWD_DEFINED__
    __ISpGrammarBuilder2_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpRecoGrammar2_FWD_DEFINED__
    ifndef __ISpRecoGrammar2_FWD_DEFINED__
    __ISpRecoGrammar2_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpeechResourceLoader_FWD_DEFINED__
    ifndef __ISpeechResourceLoader_FWD_DEFINED__
    __ISpeechResourceLoader_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpRecoContext_FWD_DEFINED__
    ifndef __ISpRecoContext_FWD_DEFINED__
    __ISpRecoContext_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpRecoContext2_FWD_DEFINED__
    ifndef __ISpRecoContext2_FWD_DEFINED__
    __ISpRecoContext2_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpProperties_FWD_DEFINED__
    ifndef __ISpProperties_FWD_DEFINED__
    __ISpProperties_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpRecognizer_FWD_DEFINED__
    ifndef __ISpRecognizer_FWD_DEFINED__
    __ISpRecognizer_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpSerializeState_FWD_DEFINED__
    ifndef __ISpSerializeState_FWD_DEFINED__
    __ISpSerializeState_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpRecognizer2_FWD_DEFINED__
    ifndef __ISpRecognizer2_FWD_DEFINED__
    __ISpRecognizer2_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpEnginePronunciation_FWD_DEFINED__
    ifndef __ISpEnginePronunciation_FWD_DEFINED__
    __ISpEnginePronunciation_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpDisplayAlternates_FWD_DEFINED__
    ifndef __ISpDisplayAlternates_FWD_DEFINED__
    __ISpDisplayAlternates_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpeechDataKey_FWD_DEFINED__
    ifndef __ISpeechDataKey_FWD_DEFINED__
    __ISpeechDataKey_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpeechObjectToken_FWD_DEFINED__
    ifndef __ISpeechObjectToken_FWD_DEFINED__
    __ISpeechObjectToken_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpeechObjectTokens_FWD_DEFINED__
    ifndef __ISpeechObjectTokens_FWD_DEFINED__
    __ISpeechObjectTokens_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpeechObjectTokenCategory_FWD_DEFINED__
    ifndef __ISpeechObjectTokenCategory_FWD_DEFINED__
    __ISpeechObjectTokenCategory_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpeechAudioBufferInfo_FWD_DEFINED__
    ifndef __ISpeechAudioBufferInfo_FWD_DEFINED__
    __ISpeechAudioBufferInfo_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpeechAudioStatus_FWD_DEFINED__
    ifndef __ISpeechAudioStatus_FWD_DEFINED__
    __ISpeechAudioStatus_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpeechAudioFormat_FWD_DEFINED__
    ifndef __ISpeechAudioFormat_FWD_DEFINED__
    __ISpeechAudioFormat_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpeechWaveFormatEx_FWD_DEFINED__
    ifndef __ISpeechWaveFormatEx_FWD_DEFINED__
    __ISpeechWaveFormatEx_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpeechBaseStream_FWD_DEFINED__
    ifndef __ISpeechBaseStream_FWD_DEFINED__
    __ISpeechBaseStream_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpeechFileStream_FWD_DEFINED__
    ifndef __ISpeechFileStream_FWD_DEFINED__
    __ISpeechFileStream_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpeechMemoryStream_FWD_DEFINED__
    ifndef __ISpeechMemoryStream_FWD_DEFINED__
    __ISpeechMemoryStream_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpeechCustomStream_FWD_DEFINED__
    ifndef __ISpeechCustomStream_FWD_DEFINED__
    __ISpeechCustomStream_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpeechAudio_FWD_DEFINED__
    ifndef __ISpeechAudio_FWD_DEFINED__
    __ISpeechAudio_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpeechMMSysAudio_FWD_DEFINED__
    ifndef __ISpeechMMSysAudio_FWD_DEFINED__
    __ISpeechMMSysAudio_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpeechVoice_FWD_DEFINED__
    ifndef __ISpeechVoice_FWD_DEFINED__
    __ISpeechVoice_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpeechVoiceStatus_FWD_DEFINED__
    ifndef __ISpeechVoiceStatus_FWD_DEFINED__
    __ISpeechVoiceStatus_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef ___ISpeechVoiceEvents_FWD_DEFINED__
    ifndef ___ISpeechVoiceEvents_FWD_DEFINED__
    ___ISpeechVoiceEvents_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpeechRecognizer_FWD_DEFINED__
    ifndef __ISpeechRecognizer_FWD_DEFINED__
    __ISpeechRecognizer_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpeechRecognizerStatus_FWD_DEFINED__
    ifndef __ISpeechRecognizerStatus_FWD_DEFINED__
    __ISpeechRecognizerStatus_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpeechRecoContext_FWD_DEFINED__
    ifndef __ISpeechRecoContext_FWD_DEFINED__
    __ISpeechRecoContext_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpeechRecoGrammar_FWD_DEFINED__
    ifndef __ISpeechRecoGrammar_FWD_DEFINED__
    __ISpeechRecoGrammar_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef ___ISpeechRecoContextEvents_FWD_DEFINED__
    ifndef ___ISpeechRecoContextEvents_FWD_DEFINED__
    ___ISpeechRecoContextEvents_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpeechGrammarRule_FWD_DEFINED__
    ifndef __ISpeechGrammarRule_FWD_DEFINED__
    __ISpeechGrammarRule_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpeechGrammarRules_FWD_DEFINED__
    ifndef __ISpeechGrammarRules_FWD_DEFINED__
    __ISpeechGrammarRules_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpeechGrammarRuleState_FWD_DEFINED__
    ifndef __ISpeechGrammarRuleState_FWD_DEFINED__
    __ISpeechGrammarRuleState_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpeechGrammarRuleStateTransition_FWD_DEFINED__
    ifndef __ISpeechGrammarRuleStateTransition_FWD_DEFINED__
    __ISpeechGrammarRuleStateTransition_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpeechGrammarRuleStateTransitions_FWD_DEFINED__
    ifndef __ISpeechGrammarRuleStateTransitions_FWD_DEFINED__
    __ISpeechGrammarRuleStateTransitions_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpeechTextSelectionInformation_FWD_DEFINED__
    ifndef __ISpeechTextSelectionInformation_FWD_DEFINED__
    __ISpeechTextSelectionInformation_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpeechRecoResult_FWD_DEFINED__
    ifndef __ISpeechRecoResult_FWD_DEFINED__
    __ISpeechRecoResult_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpeechRecoResult2_FWD_DEFINED__
    ifndef __ISpeechRecoResult2_FWD_DEFINED__
    __ISpeechRecoResult2_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpeechRecoResultTimes_FWD_DEFINED__
    ifndef __ISpeechRecoResultTimes_FWD_DEFINED__
    __ISpeechRecoResultTimes_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpeechPhraseAlternate_FWD_DEFINED__
    ifndef __ISpeechPhraseAlternate_FWD_DEFINED__
    __ISpeechPhraseAlternate_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpeechPhraseAlternates_FWD_DEFINED__
    ifndef __ISpeechPhraseAlternates_FWD_DEFINED__
    __ISpeechPhraseAlternates_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpeechPhraseInfo_FWD_DEFINED__
    ifndef __ISpeechPhraseInfo_FWD_DEFINED__
    __ISpeechPhraseInfo_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpeechPhraseElement_FWD_DEFINED__
    ifndef __ISpeechPhraseElement_FWD_DEFINED__
    __ISpeechPhraseElement_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpeechPhraseElements_FWD_DEFINED__
    ifndef __ISpeechPhraseElements_FWD_DEFINED__
    __ISpeechPhraseElements_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpeechPhraseReplacement_FWD_DEFINED__
    ifndef __ISpeechPhraseReplacement_FWD_DEFINED__
    __ISpeechPhraseReplacement_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpeechPhraseReplacements_FWD_DEFINED__
    ifndef __ISpeechPhraseReplacements_FWD_DEFINED__
    __ISpeechPhraseReplacements_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpeechPhraseProperty_FWD_DEFINED__
    ifndef __ISpeechPhraseProperty_FWD_DEFINED__
    __ISpeechPhraseProperty_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpeechPhraseProperties_FWD_DEFINED__
    ifndef __ISpeechPhraseProperties_FWD_DEFINED__
    __ISpeechPhraseProperties_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpeechPhraseRule_FWD_DEFINED__
    ifndef __ISpeechPhraseRule_FWD_DEFINED__
    __ISpeechPhraseRule_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpeechPhraseRules_FWD_DEFINED__
    ifndef __ISpeechPhraseRules_FWD_DEFINED__
    __ISpeechPhraseRules_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpeechLexicon_FWD_DEFINED__
    ifndef __ISpeechLexicon_FWD_DEFINED__
    __ISpeechLexicon_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpeechLexiconWords_FWD_DEFINED__
    ifndef __ISpeechLexiconWords_FWD_DEFINED__
    __ISpeechLexiconWords_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpeechLexiconWord_FWD_DEFINED__
    ifndef __ISpeechLexiconWord_FWD_DEFINED__
    __ISpeechLexiconWord_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpeechLexiconPronunciations_FWD_DEFINED__
    ifndef __ISpeechLexiconPronunciations_FWD_DEFINED__
    __ISpeechLexiconPronunciations_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpeechLexiconPronunciation_FWD_DEFINED__
    ifndef __ISpeechLexiconPronunciation_FWD_DEFINED__
    __ISpeechLexiconPronunciation_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpeechXMLRecoResult_FWD_DEFINED__
    ifndef __ISpeechXMLRecoResult_FWD_DEFINED__
    __ISpeechXMLRecoResult_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpeechRecoResultDispatch_FWD_DEFINED__
    ifndef __ISpeechRecoResultDispatch_FWD_DEFINED__
    __ISpeechRecoResultDispatch_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpeechPhraseInfoBuilder_FWD_DEFINED__
    ifndef __ISpeechPhraseInfoBuilder_FWD_DEFINED__
    __ISpeechPhraseInfoBuilder_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpeechPhoneConverter_FWD_DEFINED__
    ifndef __ISpeechPhoneConverter_FWD_DEFINED__
    __ISpeechPhoneConverter_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __SpNotifyTranslator_FWD_DEFINED__
    ifndef __SpNotifyTranslator_FWD_DEFINED__
    __SpNotifyTranslator_FWD_DEFINED__ equ <>
    endif
    ;[...]
  endif
  ifndef __SpObjectTokenCategory_FWD_DEFINED__
    ifndef __SpObjectTokenCategory_FWD_DEFINED__
    __SpObjectTokenCategory_FWD_DEFINED__ equ <>
    endif
    ;[...]
  endif
  ifndef __SpObjectToken_FWD_DEFINED__
    ifndef __SpObjectToken_FWD_DEFINED__
    __SpObjectToken_FWD_DEFINED__ equ <>
    endif
    ;[...]
  endif
  ifndef __SpResourceManager_FWD_DEFINED__
    ifndef __SpResourceManager_FWD_DEFINED__
    __SpResourceManager_FWD_DEFINED__ equ <>
    endif
    ;[...]
  endif
  ifndef __SpStreamFormatConverter_FWD_DEFINED__
    ifndef __SpStreamFormatConverter_FWD_DEFINED__
    __SpStreamFormatConverter_FWD_DEFINED__ equ <>
    endif
    ;[...]
  endif
  ifndef __SpMMAudioEnum_FWD_DEFINED__
    ifndef __SpMMAudioEnum_FWD_DEFINED__
    __SpMMAudioEnum_FWD_DEFINED__ equ <>
    endif
    ;[...]
  endif
  ifndef __SpMMAudioIn_FWD_DEFINED__
    ifndef __SpMMAudioIn_FWD_DEFINED__
    __SpMMAudioIn_FWD_DEFINED__ equ <>
    endif
    ;[...]
  endif
  ifndef __SpMMAudioOut_FWD_DEFINED__
    ifndef __SpMMAudioOut_FWD_DEFINED__
    __SpMMAudioOut_FWD_DEFINED__ equ <>
    endif
    ;[...]
  endif
  ifndef __SpStream_FWD_DEFINED__
    ifndef __SpStream_FWD_DEFINED__
    __SpStream_FWD_DEFINED__ equ <>
    endif
    ;[...]
  endif
  ifndef __SpVoice_FWD_DEFINED__
    ifndef __SpVoice_FWD_DEFINED__
    __SpVoice_FWD_DEFINED__ equ <>
    endif
    ;[...]
  endif
  ifndef __SpSharedRecoContext_FWD_DEFINED__
    ifndef __SpSharedRecoContext_FWD_DEFINED__
    __SpSharedRecoContext_FWD_DEFINED__ equ <>
    endif
    ;[...]
  endif
  ifndef __SpInprocRecognizer_FWD_DEFINED__
    ifndef __SpInprocRecognizer_FWD_DEFINED__
    __SpInprocRecognizer_FWD_DEFINED__ equ <>
    endif
    ;[...]
  endif
  ifndef __SpSharedRecognizer_FWD_DEFINED__
    ifndef __SpSharedRecognizer_FWD_DEFINED__
    __SpSharedRecognizer_FWD_DEFINED__ equ <>
    endif
    ;[...]
  endif
  ifndef __SpLexicon_FWD_DEFINED__
    ifndef __SpLexicon_FWD_DEFINED__
    __SpLexicon_FWD_DEFINED__ equ <>
    endif
    ;[...]
  endif
  ifndef __SpUnCompressedLexicon_FWD_DEFINED__
    ifndef __SpUnCompressedLexicon_FWD_DEFINED__
    __SpUnCompressedLexicon_FWD_DEFINED__ equ <>
    endif
    ;[...]
  endif
  ifndef __SpCompressedLexicon_FWD_DEFINED__
    ifndef __SpCompressedLexicon_FWD_DEFINED__
    __SpCompressedLexicon_FWD_DEFINED__ equ <>
    endif
    ;[...]
  endif
  ifndef __SpShortcut_FWD_DEFINED__
    ifndef __SpShortcut_FWD_DEFINED__
    __SpShortcut_FWD_DEFINED__ equ <>
    endif
    ;[...]
  endif
  ifndef __SpPhoneConverter_FWD_DEFINED__
    ifndef __SpPhoneConverter_FWD_DEFINED__
    __SpPhoneConverter_FWD_DEFINED__ equ <>
    endif
    ;[...]
  endif
  ifndef __SpPhoneticAlphabetConverter_FWD_DEFINED__
    ifndef __SpPhoneticAlphabetConverter_FWD_DEFINED__
    __SpPhoneticAlphabetConverter_FWD_DEFINED__ equ <>
    endif
    ;[...]
  endif
  ifndef __SpNullPhoneConverter_FWD_DEFINED__
    ifndef __SpNullPhoneConverter_FWD_DEFINED__
    __SpNullPhoneConverter_FWD_DEFINED__ equ <>
    endif
    ;[...]
  endif
  ifndef __SpTextSelectionInformation_FWD_DEFINED__
    ifndef __SpTextSelectionInformation_FWD_DEFINED__
    __SpTextSelectionInformation_FWD_DEFINED__ equ <>
    endif
    ;[...]
  endif
  ifndef __SpPhraseInfoBuilder_FWD_DEFINED__
    ifndef __SpPhraseInfoBuilder_FWD_DEFINED__
    __SpPhraseInfoBuilder_FWD_DEFINED__ equ <>
    endif
    ;[...]
  endif
  ifndef __SpAudioFormat_FWD_DEFINED__
    ifndef __SpAudioFormat_FWD_DEFINED__
    __SpAudioFormat_FWD_DEFINED__ equ <>
    endif
    ;[...]
  endif
  ifndef __SpWaveFormatEx_FWD_DEFINED__
    ifndef __SpWaveFormatEx_FWD_DEFINED__
    __SpWaveFormatEx_FWD_DEFINED__ equ <>
    endif
    ;[...]
  endif
  ifndef __SpInProcRecoContext_FWD_DEFINED__
    ifndef __SpInProcRecoContext_FWD_DEFINED__
    __SpInProcRecoContext_FWD_DEFINED__ equ <>
    endif
    ;[...]
  endif
  ifndef __SpCustomStream_FWD_DEFINED__
    ifndef __SpCustomStream_FWD_DEFINED__
    __SpCustomStream_FWD_DEFINED__ equ <>
    endif
    ;[...]
  endif
  ifndef __SpFileStream_FWD_DEFINED__
    ifndef __SpFileStream_FWD_DEFINED__
    __SpFileStream_FWD_DEFINED__ equ <>
    endif
    ;[...]
  endif
  ifndef __SpMemoryStream_FWD_DEFINED__
    ifndef __SpMemoryStream_FWD_DEFINED__
    __SpMemoryStream_FWD_DEFINED__ equ <>
    endif
    ;[...]
  endif
  ifndef __ISpPhrase_FWD_DEFINED__
    ifndef __ISpPhrase_FWD_DEFINED__
    __ISpPhrase_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpRecoResult_FWD_DEFINED__
    ifndef __ISpRecoResult_FWD_DEFINED__
    __ISpRecoResult_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpXMLRecoResult_FWD_DEFINED__
    ifndef __ISpXMLRecoResult_FWD_DEFINED__
    __ISpXMLRecoResult_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpRecoGrammar2_FWD_DEFINED__
    ifndef __ISpRecoGrammar2_FWD_DEFINED__
    __ISpRecoGrammar2_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpeechResourceLoader_FWD_DEFINED__
    ifndef __ISpeechResourceLoader_FWD_DEFINED__
    __ISpeechResourceLoader_FWD_DEFINED__ equ <>
    endif
  endif
  include oaidl.inc
  include ocidl.inc
  ;[...]
  include winapifamily.inc
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP)
    ;[...]
    include mmsystem.inc
    SPDATAKEYLOCATION typedef SDWORD
    SPDKL_DefaultLocation equ 0
    SPDKL_CurrentUser equ 1
    SPDKL_LocalMachine equ 2
    SPDKL_CurrentConfig equ 5

    ifndef SPDUI_EngineProperties
    SPDUI_EngineProperties equ <L("EngineProperties")>
    endif
    ifndef SPDUI_AddRemoveWord
    SPDUI_AddRemoveWord equ <L("AddRemoveWord")>
    endif
    ifndef SPDUI_UserTraining
    SPDUI_UserTraining equ <L("UserTraining")>
    endif
    ifndef SPDUI_MicTraining
    SPDUI_MicTraining equ <L("MicTraining")>
    endif
    ifndef SPDUI_RecoProfileProperties
    SPDUI_RecoProfileProperties equ <L("RecoProfileProperties")>
    endif
    ifndef SPDUI_AudioProperties
    SPDUI_AudioProperties equ <L("AudioProperties")>
    endif
    ifndef SPDUI_AudioVolume
    SPDUI_AudioVolume equ <L("AudioVolume")>
    endif
    ifndef SPDUI_UserEnrollment
    SPDUI_UserEnrollment equ <L("UserEnrollment")>
    endif
    ifndef SPDUI_ShareData
    SPDUI_ShareData equ <L("ShareData")>
    endif
    ifndef SPDUI_Tutorial
    SPDUI_Tutorial equ <L("Tutorial")>
    endif
    SPSTREAMFORMAT typedef SDWORD
    SPSF_Default equ -1
    SPSF_NoAssignedFormat equ 0
    SPSF_Text equ (SPSF_NoAssignedFormat + 1)
    SPSF_NonStandardFormat equ (SPSF_Text + 1)
    SPSF_ExtendedAudioFormat equ (SPSF_NonStandardFormat + 1)
    SPSF_8kHz8BitMono equ (SPSF_ExtendedAudioFormat + 1)
    SPSF_8kHz8BitStereo equ (SPSF_8kHz8BitMono + 1)
    SPSF_8kHz16BitMono equ (SPSF_8kHz8BitStereo + 1)
    SPSF_8kHz16BitStereo equ (SPSF_8kHz16BitMono + 1)
    SPSF_11kHz8BitMono equ (SPSF_8kHz16BitStereo + 1)
    SPSF_11kHz8BitStereo equ (SPSF_11kHz8BitMono + 1)
    SPSF_11kHz16BitMono equ (SPSF_11kHz8BitStereo + 1)
    SPSF_11kHz16BitStereo equ (SPSF_11kHz16BitMono + 1)
    SPSF_12kHz8BitMono equ (SPSF_11kHz16BitStereo + 1)
    SPSF_12kHz8BitStereo equ (SPSF_12kHz8BitMono + 1)
    SPSF_12kHz16BitMono equ (SPSF_12kHz8BitStereo + 1)
    SPSF_12kHz16BitStereo equ (SPSF_12kHz16BitMono + 1)
    SPSF_16kHz8BitMono equ (SPSF_12kHz16BitStereo + 1)
    SPSF_16kHz8BitStereo equ (SPSF_16kHz8BitMono + 1)
    SPSF_16kHz16BitMono equ (SPSF_16kHz8BitStereo + 1)
    SPSF_16kHz16BitStereo equ (SPSF_16kHz16BitMono + 1)
    SPSF_22kHz8BitMono equ (SPSF_16kHz16BitStereo + 1)
    SPSF_22kHz8BitStereo equ (SPSF_22kHz8BitMono + 1)
    SPSF_22kHz16BitMono equ (SPSF_22kHz8BitStereo + 1)
    SPSF_22kHz16BitStereo equ (SPSF_22kHz16BitMono + 1)
    SPSF_24kHz8BitMono equ (SPSF_22kHz16BitStereo + 1)
    SPSF_24kHz8BitStereo equ (SPSF_24kHz8BitMono + 1)
    SPSF_24kHz16BitMono equ (SPSF_24kHz8BitStereo + 1)
    SPSF_24kHz16BitStereo equ (SPSF_24kHz16BitMono + 1)
    SPSF_32kHz8BitMono equ (SPSF_24kHz16BitStereo + 1)
    SPSF_32kHz8BitStereo equ (SPSF_32kHz8BitMono + 1)
    SPSF_32kHz16BitMono equ (SPSF_32kHz8BitStereo + 1)
    SPSF_32kHz16BitStereo equ (SPSF_32kHz16BitMono + 1)
    SPSF_44kHz8BitMono equ (SPSF_32kHz16BitStereo + 1)
    SPSF_44kHz8BitStereo equ (SPSF_44kHz8BitMono + 1)
    SPSF_44kHz16BitMono equ (SPSF_44kHz8BitStereo + 1)
    SPSF_44kHz16BitStereo equ (SPSF_44kHz16BitMono + 1)
    SPSF_48kHz8BitMono equ (SPSF_44kHz16BitStereo + 1)
    SPSF_48kHz8BitStereo equ (SPSF_48kHz8BitMono + 1)
    SPSF_48kHz16BitMono equ (SPSF_48kHz8BitStereo + 1)
    SPSF_48kHz16BitStereo equ (SPSF_48kHz16BitMono + 1)
    SPSF_TrueSpeech_8kHz1BitMono equ (SPSF_48kHz16BitStereo + 1)
    SPSF_CCITT_ALaw_8kHzMono equ (SPSF_TrueSpeech_8kHz1BitMono + 1)
    SPSF_CCITT_ALaw_8kHzStereo equ (SPSF_CCITT_ALaw_8kHzMono + 1)
    SPSF_CCITT_ALaw_11kHzMono equ (SPSF_CCITT_ALaw_8kHzStereo + 1)
    SPSF_CCITT_ALaw_11kHzStereo equ (SPSF_CCITT_ALaw_11kHzMono + 1)
    SPSF_CCITT_ALaw_22kHzMono equ (SPSF_CCITT_ALaw_11kHzStereo + 1)
    SPSF_CCITT_ALaw_22kHzStereo equ (SPSF_CCITT_ALaw_22kHzMono + 1)
    SPSF_CCITT_ALaw_44kHzMono equ (SPSF_CCITT_ALaw_22kHzStereo + 1)
    SPSF_CCITT_ALaw_44kHzStereo equ (SPSF_CCITT_ALaw_44kHzMono + 1)
    SPSF_CCITT_uLaw_8kHzMono equ (SPSF_CCITT_ALaw_44kHzStereo + 1)
    SPSF_CCITT_uLaw_8kHzStereo equ (SPSF_CCITT_uLaw_8kHzMono + 1)
    SPSF_CCITT_uLaw_11kHzMono equ (SPSF_CCITT_uLaw_8kHzStereo + 1)
    SPSF_CCITT_uLaw_11kHzStereo equ (SPSF_CCITT_uLaw_11kHzMono + 1)
    SPSF_CCITT_uLaw_22kHzMono equ (SPSF_CCITT_uLaw_11kHzStereo + 1)
    SPSF_CCITT_uLaw_22kHzStereo equ (SPSF_CCITT_uLaw_22kHzMono + 1)
    SPSF_CCITT_uLaw_44kHzMono equ (SPSF_CCITT_uLaw_22kHzStereo + 1)
    SPSF_CCITT_uLaw_44kHzStereo equ (SPSF_CCITT_uLaw_44kHzMono + 1)
    SPSF_ADPCM_8kHzMono equ (SPSF_CCITT_uLaw_44kHzStereo + 1)
    SPSF_ADPCM_8kHzStereo equ (SPSF_ADPCM_8kHzMono + 1)
    SPSF_ADPCM_11kHzMono equ (SPSF_ADPCM_8kHzStereo + 1)
    SPSF_ADPCM_11kHzStereo equ (SPSF_ADPCM_11kHzMono + 1)
    SPSF_ADPCM_22kHzMono equ (SPSF_ADPCM_11kHzStereo + 1)
    SPSF_ADPCM_22kHzStereo equ (SPSF_ADPCM_22kHzMono + 1)
    SPSF_ADPCM_44kHzMono equ (SPSF_ADPCM_22kHzStereo + 1)
    SPSF_ADPCM_44kHzStereo equ (SPSF_ADPCM_44kHzMono + 1)
    SPSF_GSM610_8kHzMono equ (SPSF_ADPCM_44kHzStereo + 1)
    SPSF_GSM610_11kHzMono equ (SPSF_GSM610_8kHzMono + 1)
    SPSF_GSM610_22kHzMono equ (SPSF_GSM610_11kHzMono + 1)
    SPSF_GSM610_44kHzMono equ (SPSF_GSM610_22kHzMono + 1)
    SPSF_NUM_FORMATS equ (SPSF_GSM610_44kHzMono + 1)

    externdef SPDFID_Text:GUID
    externdef SPDFID_WaveFormatEx:GUID
    ifndef SPREG_USER_ROOT
    SPREG_USER_ROOT equ <L("HKEY_CURRENT_USER\SOFTWARE\Microsoft\Speech")>
    endif
    ifndef SPREG_LOCAL_MACHINE_ROOT
    SPREG_LOCAL_MACHINE_ROOT equ <L("HKEY_LOCAL_MACHINE\SOFTWARE\Microsoft\Speech")>
    endif
    ifndef SPCAT_AUDIOOUT
    SPCAT_AUDIOOUT equ <L("HKEY_LOCAL_MACHINE\SOFTWARE\Microsoft\Speech\AudioOutput")>
    endif
    ifndef SPCAT_AUDIOIN
    SPCAT_AUDIOIN equ <L("HKEY_LOCAL_MACHINE\SOFTWARE\Microsoft\Speech\AudioInput")>
    endif
    ifndef SPCAT_VOICES
    SPCAT_VOICES equ <L("HKEY_LOCAL_MACHINE\SOFTWARE\Microsoft\Speech\Voices")>
    endif
    ifndef SPCAT_RECOGNIZERS
    SPCAT_RECOGNIZERS equ <L("HKEY_LOCAL_MACHINE\SOFTWARE\Microsoft\Speech\Recognizers")>
    endif
    ifndef SPCAT_APPLEXICONS
    SPCAT_APPLEXICONS equ <L("HKEY_LOCAL_MACHINE\SOFTWARE\Microsoft\Speech\AppLexicons")>
    endif
    ifndef SPCAT_PHONECONVERTERS
    SPCAT_PHONECONVERTERS equ <L("HKEY_LOCAL_MACHINE\SOFTWARE\Microsoft\Speech\PhoneConverters")>
    endif
    ifndef SPCAT_TEXTNORMALIZERS
    SPCAT_TEXTNORMALIZERS equ <L("HKEY_LOCAL_MACHINE\SOFTWARE\Microsoft\Speech\TextNormalizers")>
    endif
    ifndef SPCAT_RECOPROFILES
    SPCAT_RECOPROFILES equ <L("HKEY_CURRENT_USER\SOFTWARE\Microsoft\Speech\RecoProfiles")>
    endif
    ifndef SPMMSYS_AUDIO_IN_TOKEN_ID
    SPMMSYS_AUDIO_IN_TOKEN_ID equ <L("HKEY_LOCAL_MACHINE\SOFTWARE\Microsoft\Speech\AudioInput\TokenEnums\MMAudioIn\")>
    endif
    ifndef SPMMSYS_AUDIO_OUT_TOKEN_ID
    SPMMSYS_AUDIO_OUT_TOKEN_ID equ <L("HKEY_LOCAL_MACHINE\SOFTWARE\Microsoft\Speech\AudioOutput\TokenEnums\MMAudioOut\")>
    endif
    ifndef SPCURRENT_USER_LEXICON_TOKEN_ID
    SPCURRENT_USER_LEXICON_TOKEN_ID equ <L("HKEY_CURRENT_USER\SOFTWARE\Microsoft\Speech\CurrentUserLexicon")>
    endif
    ifndef SPCURRENT_USER_SHORTCUT_TOKEN_ID
    SPCURRENT_USER_SHORTCUT_TOKEN_ID equ <L("HKEY_CURRENT_USER\SOFTWARE\Microsoft\Speech\CurrentUserShortcut")>
    endif
    ifndef SPTOKENVALUE_CLSID
    SPTOKENVALUE_CLSID equ <L("CLSID")>
    endif
    ifndef SPTOKENKEY_FILES
    SPTOKENKEY_FILES equ <L("Files")>
    endif
    ifndef SPTOKENKEY_UI
    SPTOKENKEY_UI equ <L("UI")>
    endif
    ifndef SPTOKENKEY_ATTRIBUTES
    SPTOKENKEY_ATTRIBUTES equ <L("Attributes")>
    endif
    ifndef SPTOKENKEY_RETAINEDAUDIO
    SPTOKENKEY_RETAINEDAUDIO equ <L("SecondsPerRetainedAudioEvent")>
    endif
    ifndef SPTOKENKEY_AUDIO_LATENCY_WARNING
    SPTOKENKEY_AUDIO_LATENCY_WARNING equ <L("LatencyWarningThreshold")>
    endif
    ifndef SPTOKENKEY_AUDIO_LATENCY_TRUNCATE
    SPTOKENKEY_AUDIO_LATENCY_TRUNCATE equ <L("LatencyTruncateThreshold")>
    endif
    ifndef SPTOKENKEY_AUDIO_LATENCY_UPDATE_INTERVAL
    SPTOKENKEY_AUDIO_LATENCY_UPDATE_INTERVAL equ <L("LatencyUpdateInterval")>
    endif
    ifndef SPVOICECATEGORY_TTSRATE
    SPVOICECATEGORY_TTSRATE equ <L("DefaultTTSRate")>
    endif
    ifndef SPPROP_RESOURCE_USAGE
    SPPROP_RESOURCE_USAGE equ <L("ResourceUsage")>
    endif
    ifndef SPPROP_HIGH_CONFIDENCE_THRESHOLD
    SPPROP_HIGH_CONFIDENCE_THRESHOLD equ <L("HighConfidenceThreshold")>
    endif
    ifndef SPPROP_NORMAL_CONFIDENCE_THRESHOLD
    SPPROP_NORMAL_CONFIDENCE_THRESHOLD equ <L("NormalConfidenceThreshold")>
    endif
    ifndef SPPROP_LOW_CONFIDENCE_THRESHOLD
    SPPROP_LOW_CONFIDENCE_THRESHOLD equ <L("LowConfidenceThreshold")>
    endif
    ifndef SPPROP_RESPONSE_SPEED
    SPPROP_RESPONSE_SPEED equ <L("ResponseSpeed")>
    endif
    ifndef SPPROP_COMPLEX_RESPONSE_SPEED
    SPPROP_COMPLEX_RESPONSE_SPEED equ <L("ComplexResponseSpeed")>
    endif
    ifndef SPPROP_ADAPTATION_ON
    SPPROP_ADAPTATION_ON equ <L("AdaptationOn")>
    endif
    ifndef SPPROP_PERSISTED_BACKGROUND_ADAPTATION
    SPPROP_PERSISTED_BACKGROUND_ADAPTATION equ <L("PersistedBackgroundAdaptation")>
    endif
    ifndef SPPROP_PERSISTED_LANGUAGE_MODEL_ADAPTATION
    SPPROP_PERSISTED_LANGUAGE_MODEL_ADAPTATION equ <L("PersistedLanguageModelAdaptation")>
    endif
    ifndef SPPROP_UX_IS_LISTENING
    SPPROP_UX_IS_LISTENING equ <L("UXIsListening")>
    endif
    ifndef SPTOPIC_SPELLING
    SPTOPIC_SPELLING equ <L("Spelling")>
    endif
    ifndef SPWILDCARD
    SPWILDCARD equ <L("...")>
    endif
    ifndef SPDICTATION
    SPDICTATION equ <L("*")>
    endif
    ifndef SPINFDICTATION
    SPINFDICTATION equ <L("*+")>
    endif
    ifndef SPREG_SAFE_USER_TOKENS
    SPREG_SAFE_USER_TOKENS equ <L("HKEY_LOCAL_MACHINE\SOFTWARE\Microsoft\Speech\UserTokens")>
    endif
    ifndef SP_LOW_CONFIDENCE
    SP_LOW_CONFIDENCE equ (- 1)
    endif
    ifndef SP_NORMAL_CONFIDENCE
    SP_NORMAL_CONFIDENCE equ (0)
    endif
    ifndef SP_HIGH_CONFIDENCE
    SP_HIGH_CONFIDENCE equ (+ 1)
    endif
    ifndef DEFAULT_WEIGHT
    DEFAULT_WEIGHT equ (1)
    endif
    ifndef SP_MAX_WORD_LENGTH
    SP_MAX_WORD_LENGTH equ (128)
    endif
    ifndef SP_MAX_PRON_LENGTH
    SP_MAX_PRON_LENGTH equ (384)
    endif
    ifndef SP_EMULATE_RESULT
    SP_EMULATE_RESULT equ (40000000h)
    endif
    ISpNotifyCallback typedef ptr
    SPNOTIFYCALLBACK typedef proto :WPARAM, :LPARAM
    externdef __MIDL_itf_sapi53_0000_0000_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_sapi53_0000_0000_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __ISpNotifySource_INTERFACE_DEFINED__
      ifndef __ISpNotifySource_INTERFACE_DEFINED__
      __ISpNotifySource_INTERFACE_DEFINED__ equ <>
      endif
      externdef IID_ISpNotifySource:IID
      ;[...]
      COM_INTERFACE_BEG ISpNotifySource, IUnknown, <5EFF4AEF-8487-11D2-961C-00C04F8EE628>
        COM_MTD_STD SetNotifySink, ptr ISpNotifySink
        COM_MTD_STD SetNotifyWindowMessage, HWND, UINT, WPARAM, LPARAM
        COM_MTD_STD SetNotifyCallbackFunction, ptr SPNOTIFYCALLBACK, WPARAM, LPARAM
        COM_MTD_STD SetNotifyCallbackInterface, ptr ISpNotifyCallback, WPARAM, LPARAM
        COM_MTD_STD SetNotifyWin32Event
        COM_MTD_STD WaitForNotifyEvent, DWORD
        COM_MTD_STD GetNotifyEventHandle
      COM_INTERFACE_END
    endif
    ifndef __ISpNotifySink_INTERFACE_DEFINED__
      ifndef __ISpNotifySink_INTERFACE_DEFINED__
      __ISpNotifySink_INTERFACE_DEFINED__ equ <>
      endif
      externdef IID_ISpNotifySink:IID
      ;[...]
      COM_INTERFACE_BEG ISpNotifySink, IUnknown, <259684DC-37C3-11D2-9603-00C04F8EE628>
        COM_MTD_STD Notify
      COM_INTERFACE_END
    endif
    ifndef __ISpNotifyTranslator_INTERFACE_DEFINED__
      ifndef __ISpNotifyTranslator_INTERFACE_DEFINED__
      __ISpNotifyTranslator_INTERFACE_DEFINED__ equ <>
      endif
      externdef IID_ISpNotifyTranslator:IID
      ;[...]
      COM_INTERFACE_BEG ISpNotifyTranslator, ISpNotifySink, <ACA16614-5D3D-11D2-960E-00C04F8EE628>
        COM_MTD_STD InitWindowMessage, HWND, UINT, WPARAM, LPARAM
        COM_MTD_STD InitCallback, ptr SPNOTIFYCALLBACK, WPARAM, LPARAM
        COM_MTD_STD InitSpNotifyCallback, ptr ISpNotifyCallback, WPARAM, LPARAM
        COM_MTD_STD InitWin32Event, HANDLE, BOOL
        COM_MTD_STD Wait_, DWORD
        COM_MTD_STD GetEventHandle
      COM_INTERFACE_END
    endif
    ifndef __ISpDataKey_INTERFACE_DEFINED__
      ifndef __ISpDataKey_INTERFACE_DEFINED__
      __ISpDataKey_INTERFACE_DEFINED__ equ <>
      endif
      externdef IID_ISpDataKey:IID
      ;[...]
      COM_INTERFACE_BEG ISpDataKey, IUnknown, <14056581-E16C-11D2-BB90-00C04F8EE6C0>
        COM_MTD_STD SetData, LPCWSTR, ULONG, ptr BYTE
        COM_MTD_STD GetData, LPCWSTR, ptr ULONG, ptr BYTE
        COM_MTD_STD SetStringValue, LPCWSTR, LPCWSTR
        COM_MTD_STD GetStringValue, LPCWSTR, ptr LPWSTR
        COM_MTD_STD SetDWORD, LPCWSTR, DWORD
        COM_MTD_STD GetDWORD, LPCWSTR, ptr DWORD
        COM_MTD_STD OpenKey, LPCWSTR, ptr ptr ISpDataKey
        COM_MTD_STD CreateKey, LPCWSTR, ptr ptr ISpDataKey
        COM_MTD_STD DeleteKey, LPCWSTR
        COM_MTD_STD DeleteValue, LPCWSTR
        COM_MTD_STD EnumKeys, ULONG, ptr LPWSTR
        COM_MTD_STD EnumValues, ULONG, ptr LPWSTR
      COM_INTERFACE_END
    endif
    ifndef __ISpRegDataKey_INTERFACE_DEFINED__
      ifndef __ISpRegDataKey_INTERFACE_DEFINED__
      __ISpRegDataKey_INTERFACE_DEFINED__ equ <>
      endif
      externdef IID_ISpRegDataKey:IID
      ;[...]
      COM_INTERFACE_BEG ISpRegDataKey, ISpDataKey, <92A66E2B-C830-4149-83DF-6FC2BA1E7A5B>
        COM_MTD_STD SetKey, HKEY, BOOL
      COM_INTERFACE_END
    endif
    ifndef __ISpObjectTokenCategory_INTERFACE_DEFINED__
      ifndef __ISpObjectTokenCategory_INTERFACE_DEFINED__
      __ISpObjectTokenCategory_INTERFACE_DEFINED__ equ <>
      endif
      externdef IID_ISpObjectTokenCategory:IID
      ;[...]
      COM_INTERFACE_BEG ISpObjectTokenCategory, ISpDataKey, <2D3D3845-39AF-4850-BBF9-40B49780011D>
        COM_MTD_STD SetId, LPCWSTR, BOOL
        COM_MTD_STD GetId, ptr LPWSTR
        COM_MTD_STD GetDataKey, SPDATAKEYLOCATION, ptr ptr ISpDataKey
        COM_MTD_STD EnumTokens, LPCWSTR, LPCWSTR, ptr ptr IEnumSpObjectTokens
        COM_MTD_STD SetDefaultTokenId, LPCWSTR
        COM_MTD_STD GetDefaultTokenId, ptr LPWSTR
      COM_INTERFACE_END
    endif
    ifndef __ISpObjectToken_INTERFACE_DEFINED__
      ifndef __ISpObjectToken_INTERFACE_DEFINED__
      __ISpObjectToken_INTERFACE_DEFINED__ equ <>
      endif
      externdef IID_ISpObjectToken:IID
      ;[...]
      COM_INTERFACE_BEG ISpObjectToken, ISpDataKey, <14056589-E16C-11D2-BB90-00C04F8EE6C0>
        COM_MTD_STD SetId, LPCWSTR, LPCWSTR, BOOL
        COM_MTD_STD GetId, ptr LPWSTR
        COM_MTD_STD GetCategory, ptr ptr ISpObjectTokenCategory
        COM_MTD_STD CreateInstance, ptr IUnknown, DWORD, REFIID, ptr ptr
        COM_MTD_STD GetStorageFileName, REFCLSID, LPCWSTR, LPCWSTR, ULONG, ptr LPWSTR
        COM_MTD_STD RemoveStorageFileName, REFCLSID, LPCWSTR, BOOL
        COM_MTD_STD Remove, ptr CLSID
        COM_MTD_STD IsUISupported, LPCWSTR, ptr, ULONG, ptr IUnknown, ptr BOOL
        COM_MTD_STD DisplayUI, HWND, LPCWSTR, LPCWSTR, ptr, ULONG, ptr IUnknown
        COM_MTD_STD MatchesAttributes, LPCWSTR, ptr BOOL
      COM_INTERFACE_END
    endif
    ifndef __ISpObjectTokenInit_INTERFACE_DEFINED__
      ifndef __ISpObjectTokenInit_INTERFACE_DEFINED__
      __ISpObjectTokenInit_INTERFACE_DEFINED__ equ <>
      endif
      externdef IID_ISpObjectTokenInit:IID
      ;[...]
      COM_INTERFACE_BEG ISpObjectTokenInit, ISpObjectToken, <B8AAB0CF-346F-49D8-9499-C8B03F161D51>
        COM_MTD_STD InitFromDataKey, LPCWSTR, LPCWSTR, ptr ISpDataKey
      COM_INTERFACE_END
    endif
    ifndef __IEnumSpObjectTokens_INTERFACE_DEFINED__
      ifndef __IEnumSpObjectTokens_INTERFACE_DEFINED__
      __IEnumSpObjectTokens_INTERFACE_DEFINED__ equ <>
      endif
      externdef IID_IEnumSpObjectTokens:IID
      ;[...]
      COM_INTERFACE_BEG IEnumSpObjectTokens, IUnknown, <06B64F9E-7FDA-11D2-B4F2-00C04F797396>
        COM_MTD_STD Next, ULONG, ptr ptr ISpObjectToken, ptr ULONG
        COM_MTD_STD Skip, ULONG
        COM_MTD_STD Reset
        COM_MTD_STD Clone, ptr ptr IEnumSpObjectTokens
        COM_MTD_STD Item, ULONG, ptr ptr ISpObjectToken
        COM_MTD_STD GetCount, ptr ULONG
      COM_INTERFACE_END
    endif
    ifndef __ISpObjectWithToken_INTERFACE_DEFINED__
      ifndef __ISpObjectWithToken_INTERFACE_DEFINED__
      __ISpObjectWithToken_INTERFACE_DEFINED__ equ <>
      endif
      externdef IID_ISpObjectWithToken:IID
      ;[...]
      COM_INTERFACE_BEG ISpObjectWithToken, IUnknown, <5B559F40-E952-11D2-BB91-00C04F8EE6C0>
        COM_MTD_STD SetObjectToken, ptr ISpObjectToken
        COM_MTD_STD GetObjectToken, ptr ptr ISpObjectToken
      COM_INTERFACE_END
    endif
    ifndef __ISpResourceManager_INTERFACE_DEFINED__
      ifndef __ISpResourceManager_INTERFACE_DEFINED__
      __ISpResourceManager_INTERFACE_DEFINED__ equ <>
      endif
      externdef IID_ISpResourceManager:IID
      ;[...]
      COM_INTERFACE_BEG ISpResourceManager, IServiceProvider, <93384E18-5014-43D5-ADBB-A78E055926BD>
        COM_MTD_STD SetObject_, REFGUID, ptr IUnknown
        COM_MTD_STD GetObject, REFGUID, REFCLSID, REFIID, BOOL, ptr ptr
      COM_INTERFACE_END
    endif
    SPEVENTLPARAMTYPE typedef SDWORD
    SPET_LPARAM_IS_UNDEFINED equ 0
    SPET_LPARAM_IS_TOKEN equ (SPET_LPARAM_IS_UNDEFINED + 1)
    SPET_LPARAM_IS_OBJECT equ (SPET_LPARAM_IS_TOKEN + 1)
    SPET_LPARAM_IS_POINTER equ (SPET_LPARAM_IS_OBJECT + 1)
    SPET_LPARAM_IS_STRING equ (SPET_LPARAM_IS_POINTER + 1)

    SPEVENTENUM typedef SDWORD
    SPEI_UNDEFINED equ 0
    SPEI_START_INPUT_STREAM equ 1
    SPEI_END_INPUT_STREAM equ 2
    SPEI_VOICE_CHANGE equ 3
    SPEI_TTS_BOOKMARK equ 4
    SPEI_WORD_BOUNDARY equ 5
    SPEI_PHONEME equ 6
    SPEI_SENTENCE_BOUNDARY equ 7
    SPEI_VISEME equ 8
    SPEI_TTS_AUDIO_LEVEL equ 9
    SPEI_TTS_PRIVATE equ 15
    SPEI_MIN_TTS equ 1
    SPEI_MAX_TTS equ 15
    SPEI_END_SR_STREAM equ 34
    SPEI_SOUND_START equ 35
    SPEI_SOUND_END equ 36
    SPEI_PHRASE_START equ 37
    SPEI_RECOGNITION equ 38
    SPEI_HYPOTHESIS equ 39
    SPEI_SR_BOOKMARK equ 40
    SPEI_PROPERTY_NUM_CHANGE equ 41
    SPEI_PROPERTY_STRING_CHANGE equ 42
    SPEI_FALSE_RECOGNITION equ 43
    SPEI_INTERFERENCE equ 44
    SPEI_REQUEST_UI equ 45
    SPEI_RECO_STATE_CHANGE equ 46
    SPEI_ADAPTATION equ 47
    SPEI_START_SR_STREAM equ 48
    SPEI_RECO_OTHER_CONTEXT equ 49
    SPEI_SR_AUDIO_LEVEL equ 50
    SPEI_SR_RETAINEDAUDIO equ 51
    SPEI_SR_PRIVATE equ 52
    SPEI_RESERVED4 equ 53
    SPEI_RESERVED5 equ 54
    SPEI_RESERVED6 equ 55
    SPEI_MIN_SR equ 34
    SPEI_MAX_SR equ 55
    SPEI_RESERVED1 equ 30
    SPEI_RESERVED2 equ 33
    SPEI_RESERVED3 equ 63

    ifndef SPFEI_FLAGCHECK
    SPFEI_FLAGCHECK equ ((1 shl SPEI_RESERVED1) or (1 shl SPEI_RESERVED2))
    endif
    ifndef SPFEI_ALL_TTS_EVENTS
    SPFEI_ALL_TTS_EVENTS equ (000000000000FFFEh or SPFEI_FLAGCHECK)
    endif
    ifndef SPFEI_ALL_SR_EVENTS
    SPFEI_ALL_SR_EVENTS equ (003FFFFC00000000h or SPFEI_FLAGCHECK)
    endif
    ifndef SPFEI_ALL_EVENTS
    SPFEI_ALL_EVENTS equ 0EFFFFFFFFFFFFFFFh
    endif
    SPFEI macro SPEI_ord
      exitm <((1 shl SPEI_ord) or SPFEI_FLAGCHECK)>
    endm
    ;[...]
    SPEVENT struct
      SPEVENT_REC record SPEVENT_REC_elParamType:16, SPEVENT_REC_eEventId:16
      ifdef __UASM__
      SPEVENT_BITS SPEVENT_REC <>
      else
      SPEVENT_BITS DWORD ?
      endif
      ulStreamNum ULONG ?
      ullAudioStreamOffset ULONGLONG ?
      wParam WPARAM ?
      lParam LPARAM ?
    SPEVENT ends
    SPSERIALIZEDEVENT struct
      SPSERIALIZEDEVENT_REC record SPSERIALIZEDEVENT_REC_elParamType:16, SPSERIALIZEDEVENT_REC_eEventId:16
      ifdef __UASM__
      SPSERIALIZEDEVENT_BITS SPSERIALIZEDEVENT_REC <>
      else
      SPSERIALIZEDEVENT_BITS DWORD ?
      endif
      ulStreamNum ULONG ?
      ullAudioStreamOffset ULONGLONG ?
      SerializedwParam ULONG ?
      SerializedlParam LONG ?
    SPSERIALIZEDEVENT ends
    SPSERIALIZEDEVENT64 struct
      SPSERIALIZEDEVENT64_REC record SPSERIALIZEDEVENT64_REC_elParamType:16, SPSERIALIZEDEVENT64_REC_eEventId:16
      ifdef __UASM__
      SPSERIALIZEDEVENT64_BITS SPSERIALIZEDEVENT64_REC <>
      else
      SPSERIALIZEDEVENT64_BITS DWORD ?
      endif
      ulStreamNum ULONG ?
      ullAudioStreamOffset ULONGLONG ?
      SerializedwParam ULONGLONG ?
      SerializedlParam LONGLONG ?
    SPSERIALIZEDEVENT64 ends
    SPEVENTEX struct
      SPEVENTEX_REC record SPEVENTEX_REC_elParamType:16, SPEVENTEX_REC_eEventId:16
      ifdef __UASM__
      SPEVENTEX_BITS SPEVENTEX_REC <>
      else
      SPEVENTEX_BITS DWORD ?
      endif
      ulStreamNum ULONG ?
      ullAudioStreamOffset ULONGLONG ?
      wParam WPARAM ?
      lParam LPARAM ?
      ullAudioTimeOffset ULONGLONG ?
    SPEVENTEX ends
    SPINTERFERENCE typedef SDWORD
    SPINTERFERENCE_NONE equ 0
    SPINTERFERENCE_NOISE equ (SPINTERFERENCE_NONE + 1)
    SPINTERFERENCE_NOSIGNAL equ (SPINTERFERENCE_NOISE + 1)
    SPINTERFERENCE_TOOLOUD equ (SPINTERFERENCE_NOSIGNAL + 1)
    SPINTERFERENCE_TOOQUIET equ (SPINTERFERENCE_TOOLOUD + 1)
    SPINTERFERENCE_TOOFAST equ (SPINTERFERENCE_TOOQUIET + 1)
    SPINTERFERENCE_TOOSLOW equ (SPINTERFERENCE_TOOFAST + 1)
    SPINTERFERENCE_LATENCY_WARNING equ (SPINTERFERENCE_TOOSLOW + 1)
    SPINTERFERENCE_LATENCY_TRUNCATE_BEGIN equ (SPINTERFERENCE_LATENCY_WARNING + 1)
    SPINTERFERENCE_LATENCY_TRUNCATE_END equ (SPINTERFERENCE_LATENCY_TRUNCATE_BEGIN + 1)

    SPENDSRSTREAMFLAGS typedef SDWORD
    SPESF_NONE equ 0
    SPESF_STREAM_RELEASED equ (1 shl 0)
    SPESF_EMULATED equ (1 shl 1)

    SPVFEATURE typedef SDWORD
    SPVFEATURE_STRESSED equ (1 shl 0)
    SPVFEATURE_EMPHASIS equ (1 shl 1)

    SPVISEMES typedef SDWORD
    SP_VISEME_0 equ 0
    SP_VISEME_1 equ (SP_VISEME_0 + 1)
    SP_VISEME_2 equ (SP_VISEME_1 + 1)
    SP_VISEME_3 equ (SP_VISEME_2 + 1)
    SP_VISEME_4 equ (SP_VISEME_3 + 1)
    SP_VISEME_5 equ (SP_VISEME_4 + 1)
    SP_VISEME_6 equ (SP_VISEME_5 + 1)
    SP_VISEME_7 equ (SP_VISEME_6 + 1)
    SP_VISEME_8 equ (SP_VISEME_7 + 1)
    SP_VISEME_9 equ (SP_VISEME_8 + 1)
    SP_VISEME_10 equ (SP_VISEME_9 + 1)
    SP_VISEME_11 equ (SP_VISEME_10 + 1)
    SP_VISEME_12 equ (SP_VISEME_11 + 1)
    SP_VISEME_13 equ (SP_VISEME_12 + 1)
    SP_VISEME_14 equ (SP_VISEME_13 + 1)
    SP_VISEME_15 equ (SP_VISEME_14 + 1)
    SP_VISEME_16 equ (SP_VISEME_15 + 1)
    SP_VISEME_17 equ (SP_VISEME_16 + 1)
    SP_VISEME_18 equ (SP_VISEME_17 + 1)
    SP_VISEME_19 equ (SP_VISEME_18 + 1)
    SP_VISEME_20 equ (SP_VISEME_19 + 1)
    SP_VISEME_21 equ (SP_VISEME_20 + 1)

    SPEVENTSOURCEINFO struct
      ullEventInterest ULONGLONG ?
      ullQueuedInterest ULONGLONG ?
      ulCount ULONG ?
    SPEVENTSOURCEINFO ends
    externdef __MIDL_itf_sapi53_0000_0011_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_sapi53_0000_0011_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __ISpEventSource_INTERFACE_DEFINED__
      ifndef __ISpEventSource_INTERFACE_DEFINED__
      __ISpEventSource_INTERFACE_DEFINED__ equ <>
      endif
      externdef IID_ISpEventSource:IID
      ;[...]
      COM_INTERFACE_BEG ISpEventSource, ISpNotifySource, <BE7A9CCE-5F9E-11D2-960F-00C04F8EE628>
        COM_MTD_STD SetInterest, ULONGLONG, ULONGLONG
        COM_MTD_STD GetEvents, ULONG, ptr SPEVENT, ptr ULONG
        COM_MTD_STD GetInfo, ptr SPEVENTSOURCEINFO
      COM_INTERFACE_END
    endif
    ifndef __ISpEventSource2_INTERFACE_DEFINED__
      ifndef __ISpEventSource2_INTERFACE_DEFINED__
      __ISpEventSource2_INTERFACE_DEFINED__ equ <>
      endif
      externdef IID_ISpEventSource2:IID
      ;[...]
      COM_INTERFACE_BEG ISpEventSource2, ISpEventSource, <2373A435-6A4B-429e-A6AC-D4231A61975B>
        COM_MTD_STD GetEventsEx, ULONG, ptr SPEVENTEX, ptr ULONG
      COM_INTERFACE_END
    endif
    ifndef __ISpEventSink_INTERFACE_DEFINED__
      ifndef __ISpEventSink_INTERFACE_DEFINED__
      __ISpEventSink_INTERFACE_DEFINED__ equ <>
      endif
      externdef IID_ISpEventSink:IID
      ;[...]
      COM_INTERFACE_BEG ISpEventSink, IUnknown, <BE7A9CC9-5F9E-11D2-960F-00C04F8EE628>
        COM_MTD_STD AddEvents, ptr SPEVENT, ULONG
        COM_MTD_STD GetEventInterest, ptr ULONGLONG
      COM_INTERFACE_END
    endif
    ifndef __ISpStreamFormat_INTERFACE_DEFINED__
      ifndef __ISpStreamFormat_INTERFACE_DEFINED__
      __ISpStreamFormat_INTERFACE_DEFINED__ equ <>
      endif
      externdef IID_ISpStreamFormat:IID
      ;[...]
      COM_INTERFACE_BEG ISpStreamFormat, IStream, <BED530BE-2606-4F4D-A1C0-54C5CDA5566F>
        COM_MTD_STD GetFormat, ptr GUID, ptr ptr WAVEFORMATEX
      COM_INTERFACE_END
    endif
    SPFILEMODE typedef SDWORD
    SPFM_OPEN_READONLY equ 0
    SPFM_OPEN_READWRITE equ (SPFM_OPEN_READONLY + 1)
    SPFM_CREATE equ (SPFM_OPEN_READWRITE + 1)
    SPFM_CREATE_ALWAYS equ (SPFM_CREATE + 1)
    SPFM_NUM_MODES equ (SPFM_CREATE_ALWAYS + 1)

    externdef __MIDL_itf_sapi53_0000_0015_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_sapi53_0000_0015_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __ISpStream_INTERFACE_DEFINED__
      ifndef __ISpStream_INTERFACE_DEFINED__
      __ISpStream_INTERFACE_DEFINED__ equ <>
      endif
      externdef IID_ISpStream:IID
      ;[...]
      COM_INTERFACE_BEG ISpStream, ISpStreamFormat, <12E3CCA9-7518-44C5-A5E7-BA5A79CB929E>
        COM_MTD_STD SetBaseStream, ptr IStream, REFGUID, ptr WAVEFORMATEX
        COM_MTD_STD GetBaseStream, ptr ptr IStream
        COM_MTD_STD BindToFile, LPCWSTR, SPFILEMODE, ptr GUID, ptr WAVEFORMATEX, ULONGLONG
        COM_MTD_STD Close
      COM_INTERFACE_END
    endif
    ifndef __ISpStreamFormatConverter_INTERFACE_DEFINED__
      ifndef __ISpStreamFormatConverter_INTERFACE_DEFINED__
      __ISpStreamFormatConverter_INTERFACE_DEFINED__ equ <>
      endif
      externdef IID_ISpStreamFormatConverter:IID
      ;[...]
      COM_INTERFACE_BEG ISpStreamFormatConverter, ISpStreamFormat, <678A932C-EA71-4446-9B41-78FDA6280A29>
        COM_MTD_STD SetBaseStream, ptr ISpStreamFormat, BOOL, BOOL
        COM_MTD_STD GetBaseStream, ptr ptr ISpStreamFormat
        COM_MTD_STD SetFormat, REFGUID, ptr WAVEFORMATEX
        COM_MTD_STD ResetSeekPosition
        COM_MTD_STD ScaleConvertedToBaseOffset, ULONGLONG, ptr ULONGLONG
        COM_MTD_STD ScaleBaseToConvertedOffset, ULONGLONG, ptr ULONGLONG
      COM_INTERFACE_END
    endif
    SPAUDIOSTATE typedef SDWORD
    SPAS_CLOSED equ 0
    SPAS_STOP equ (SPAS_CLOSED + 1)
    SPAS_PAUSE equ (SPAS_STOP + 1)
    SPAS_RUN equ (SPAS_PAUSE + 1)
    _SPAUDIOSTATE typedef SPAUDIOSTATE

    SPAUDIOSTATUS struct
      cbFreeBuffSpace SDWORD ?
      cbNonBlockingIO ULONG ?
      State SPAUDIOSTATE ?
      CurSeekPos ULONGLONG ?
      CurDevicePos ULONGLONG ?
      dwAudioLevel DWORD ?
      dwReserved2 DWORD ?
    SPAUDIOSTATUS ends
    SPAUDIOBUFFERINFO struct
      ulMsMinNotification ULONG ?
      ulMsBufferSize ULONG ?
      ulMsEventBias ULONG ?
    SPAUDIOBUFFERINFO ends
    externdef __MIDL_itf_sapi53_0000_0017_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_sapi53_0000_0017_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __ISpAudio_INTERFACE_DEFINED__
      ifndef __ISpAudio_INTERFACE_DEFINED__
      __ISpAudio_INTERFACE_DEFINED__ equ <>
      endif
      externdef IID_ISpAudio:IID
      ;[...]
      COM_INTERFACE_BEG ISpAudio, ISpStreamFormat, <C05C768F-FAE8-4EC2-8E07-338321C12452>
        COM_MTD_STD SetState, SPAUDIOSTATE, ULONGLONG
        COM_MTD_STD SetFormat, REFGUID, ptr WAVEFORMATEX
        COM_MTD_STD GetStatus, ptr SPAUDIOSTATUS
        COM_MTD_STD SetBufferInfo, ptr SPAUDIOBUFFERINFO
        COM_MTD_STD GetBufferInfo, ptr SPAUDIOBUFFERINFO
        COM_MTD_STD GetDefaultFormat, ptr GUID, ptr ptr WAVEFORMATEX
        COM_MTD_STD EventHandle
        COM_MTD_STD GetVolumeLevel, ptr ULONG
        COM_MTD_STD SetVolumeLevel, ULONG
        COM_MTD_STD GetBufferNotifySize, ptr ULONG
        COM_MTD_STD SetBufferNotifySize, ULONG
      COM_INTERFACE_END
    endif
    ifndef __ISpMMSysAudio_INTERFACE_DEFINED__
      ifndef __ISpMMSysAudio_INTERFACE_DEFINED__
      __ISpMMSysAudio_INTERFACE_DEFINED__ equ <>
      endif
      externdef IID_ISpMMSysAudio:IID
      ;[...]
      COM_INTERFACE_BEG ISpMMSysAudio, ISpAudio, <15806F6E-1D70-4B48-98E6-3B1A007509AB>
        COM_MTD_STD GetDeviceId, ptr UINT
        COM_MTD_STD SetDeviceId, UINT
        COM_MTD_STD GetMMHandle, ptr ptr
        COM_MTD_STD GetLineId, ptr UINT
        COM_MTD_STD SetLineId, UINT
      COM_INTERFACE_END
    endif
    ifndef __ISpTranscript_INTERFACE_DEFINED__
      ifndef __ISpTranscript_INTERFACE_DEFINED__
      __ISpTranscript_INTERFACE_DEFINED__ equ <>
      endif
      externdef IID_ISpTranscript:IID
      ;[...]
      COM_INTERFACE_BEG ISpTranscript, IUnknown, <10F63BCE-201A-11D3-AC70-00C04F8EE6C0>
        COM_MTD_STD GetTranscript, ptr LPWSTR
        COM_MTD_STD AppendTranscript, LPCWSTR
      COM_INTERFACE_END
    endif
    SPDISPLAYATTRIBUTES typedef SDWORD
    SPAF_ONE_TRAILING_SPACE equ 2h
    SPAF_TWO_TRAILING_SPACES equ 4h
    SPAF_CONSUME_LEADING_SPACES equ 8h
    SPAF_BUFFER_POSITION equ 10h
    SPAF_ALL equ 1fh
    SPAF_USER_SPECIFIED equ 80h
    SPDISPLYATTRIBUTES typedef SPDISPLAYATTRIBUTES

    SPPHONEID typedef WCHAR
    PSPPHONEID typedef LPWSTR
    PCSPPHONEID typedef LPCWSTR
    SPPHRASEELEMENT struct
      ulAudioTimeOffset ULONG ?
      ulAudioSizeTime ULONG ?
      ulAudioStreamOffset ULONG ?
      ulAudioSizeBytes ULONG ?
      ulRetainedStreamOffset ULONG ?
      ulRetainedSizeBytes ULONG ?
      pszDisplayText LPCWSTR ?
      pszLexicalForm LPCWSTR ?
      pszPronunciation POINTER ?
      bDisplayAttributes BYTE ?
      RequiredConfidence SBYTE ?
      ActualConfidence SBYTE ?
      Reserved BYTE ?
      SREngineConfidence REAL4 ?
    SPPHRASEELEMENT ends
    SPPHRASERULE struct
      pszName LPCWSTR ?
      ulId ULONG ?
      ulFirstElement ULONG ?
      ulCountOfElements ULONG ?
      pNextSibling POINTER ?
      pFirstChild POINTER ?
      SREngineConfidence REAL4 ?
      Confidence SBYTE ?
    SPPHRASERULE ends
    SPPHRASEPROPERTYUNIONTYPE typedef SDWORD
    SPPPUT_UNUSED equ 0
    SPPPUT_ARRAY_INDEX equ (SPPPUT_UNUSED + 1)

    SPPHRASEPROPERTY struct
      pszName LPCWSTR ?
      union
        ulId ULONG ?
        struct
          bType byte ?
          bReserved byte ?
          usArrayIndex WORD ?
        ends
      ends
      pszValue LPCWSTR ?
      vValue VARIANT <>
      ulFirstElement ULONG ?
      ulCountOfElements ULONG ?
      pNextSibling POINTER ?
      pFirstChild POINTER ?
      SREngineConfidence REAL4 ?
      Confidence SBYTE ?
    SPPHRASEPROPERTY ends
    SPPHRASEREPLACEMENT struct
      bDisplayAttributes BYTE ?
      pszReplacementText LPCWSTR ?
      ulFirstElement ULONG ?
      ulCountOfElements ULONG ?
    SPPHRASEREPLACEMENT ends
    SPSEMANTICERRORINFO struct
      ulLineNumber ULONG ?
      pszScriptLine LPWSTR ?
      pszSource LPWSTR ?
      pszDescription LPWSTR ?
      hrResultCode HRESULT ?
    SPSEMANTICERRORINFO ends
    SPSEMANTICFORMAT typedef SDWORD
    SPSMF_SAPI_PROPERTIES equ 0
    SPSMF_SRGS_SEMANTICINTERPRETATION_MS equ 1
    SPSMF_SRGS_SAPIPROPERTIES equ 2
    SPSMF_UPS equ 4
    SPSMF_SRGS_SEMANTICINTERPRETATION_W3C equ 8

    SPPHRASE_50 struct
      cbSize ULONG ?
      LangID WORD ?
      wHomophoneGroupId WORD ?
      ullGrammarID ULONGLONG ?
      ftStartTime ULONGLONG ?
      ullAudioStreamPosition ULONGLONG ?
      ulAudioSizeBytes ULONG ?
      ulRetainedSizeBytes ULONG ?
      ulAudioSizeTime ULONG ?
      Rule SPPHRASERULE <>
      pProperties POINTER ?
      pElements POINTER ?
      cReplacements ULONG ?
      pReplacements POINTER ?
      SREngineID GUID <>
      ulSREnginePrivateDataSize ULONG ?
      pSREnginePrivateData POINTER ?
    SPPHRASE_50 ends
    ifndef SP_SPPHRASESIZE_500
    SP_SPPHRASESIZE_500 equ <sizeof(SPPHRASE_50)>
    endif
    ;[...]
    SPPHRASE struct
      cbSize ULONG ?
      LangID WORD ?
      wHomophoneGroupId WORD ?
      ullGrammarID ULONGLONG ?
      ftStartTime ULONGLONG ?
      ullAudioStreamPosition ULONGLONG ?
      ulAudioSizeBytes ULONG ?
      ulRetainedSizeBytes ULONG ?
      ulAudioSizeTime ULONG ?
      Rule SPPHRASERULE <>
      pProperties POINTER ?
      pElements POINTER ?
      cReplacements ULONG ?
      pReplacements POINTER ?
      SREngineID GUID <>
      ulSREnginePrivateDataSize ULONG ?
      pSREnginePrivateData POINTER ?
      pSML LPWSTR ?
      pSemanticErrorInfo POINTER ?
    SPPHRASE ends
    SPSERIALIZEDPHRASE struct
      ulSerializedSize ULONG ?
    SPSERIALIZEDPHRASE ends
    SPRULE struct
      pszRuleName LPCWSTR ?
      ulRuleId ULONG ?
      dwAttributes DWORD ?
    SPRULE ends
    SPVALUETYPE typedef SDWORD
    SPDF_PROPERTY equ 1h
    SPDF_REPLACEMENT equ 2h
    SPDF_RULE equ 4h
    SPDF_DISPLAYTEXT equ 8h
    SPDF_LEXICALFORM equ 10h
    SPDF_PRONUNCIATION equ 20h
    SPDF_AUDIO equ 40h
    SPDF_ALTERNATES equ 80h
    SPDF_ALL equ 0ffh

    SPBINARYGRAMMAR struct
      ulTotalSerializedSize ULONG ?
    SPBINARYGRAMMAR ends
    SPPHRASERNG typedef SDWORD
    SPPR_ALL_ELEMENTS equ -1

    ifndef SP_GETWHOLEPHRASE
    SP_GETWHOLEPHRASE equ <SPPR_ALL_ELEMENTS>
    endif
    ifndef SPRR_ALL_ELEMENTS
    SPRR_ALL_ELEMENTS equ <SPPR_ALL_ELEMENTS>
    endif
    DECLARE_HANDLE SPSTATEHANDLE
    SPRECOEVENTFLAGS typedef SDWORD
    SPREF_AutoPause equ (1 shl 0)
    SPREF_Emulated equ (1 shl 1)
    SPREF_SMLTimeout equ (1 shl 2)
    SPREF_ExtendableParse equ (1 shl 3)
    SPREF_ReSent equ (1 shl 4)
    SPREF_Hypothesis equ (1 shl 5)
    SPREF_FalseRecognition equ (1 shl 6)

    SPPARTOFSPEECH typedef SDWORD
    SPPS_NotOverriden equ -1
    SPPS_Unknown equ 0
    SPPS_Noun equ 1000h
    SPPS_Verb equ 2000h
    SPPS_Modifier equ 3000h
    SPPS_Function equ 4000h
    SPPS_Interjection equ 5000h
    SPPS_Noncontent equ 6000h
    SPPS_LMA equ 7000h
    SPPS_SuppressWord equ 0f000h

    SPLEXICONTYPE typedef SDWORD
    eLEXTYPE_USER equ (1 shl 0)
    eLEXTYPE_APP equ (1 shl 1)
    eLEXTYPE_VENDORLEXICON equ (1 shl 2)
    eLEXTYPE_LETTERTOSOUND equ (1 shl 3)
    eLEXTYPE_MORPHOLOGY equ (1 shl 4)
    eLEXTYPE_RESERVED4 equ (1 shl 5)
    eLEXTYPE_USER_SHORTCUT equ (1 shl 6)
    eLEXTYPE_RESERVED6 equ (1 shl 7)
    eLEXTYPE_RESERVED7 equ (1 shl 8)
    eLEXTYPE_RESERVED8 equ (1 shl 9)
    eLEXTYPE_RESERVED9 equ (1 shl 10)
    eLEXTYPE_RESERVED10 equ (1 shl 11)
    eLEXTYPE_PRIVATE1 equ (1 shl 12)
    eLEXTYPE_PRIVATE2 equ (1 shl 13)
    eLEXTYPE_PRIVATE3 equ (1 shl 14)
    eLEXTYPE_PRIVATE4 equ (1 shl 15)
    eLEXTYPE_PRIVATE5 equ (1 shl 16)
    eLEXTYPE_PRIVATE6 equ (1 shl 17)
    eLEXTYPE_PRIVATE7 equ (1 shl 18)
    eLEXTYPE_PRIVATE8 equ (1 shl 19)
    eLEXTYPE_PRIVATE9 equ (1 shl 20)
    eLEXTYPE_PRIVATE10 equ (1 shl 21)
    eLEXTYPE_PRIVATE11 equ (1 shl 22)
    eLEXTYPE_PRIVATE12 equ (1 shl 23)
    eLEXTYPE_PRIVATE13 equ (1 shl 24)
    eLEXTYPE_PRIVATE14 equ (1 shl 25)
    eLEXTYPE_PRIVATE15 equ (1 shl 26)
    eLEXTYPE_PRIVATE16 equ (1 shl 27)
    eLEXTYPE_PRIVATE17 equ (1 shl 28)
    eLEXTYPE_PRIVATE18 equ (1 shl 29)
    eLEXTYPE_PRIVATE19 equ (1 shl 30)
    eLEXTYPE_PRIVATE20 equ (1 shl 31)

    SPWORDTYPE typedef SDWORD
    eWORDTYPE_ADDED equ (1 shl 0)
    eWORDTYPE_DELETED equ (1 shl 1)

    SPPRONUNCIATIONFLAGS typedef SDWORD
    ePRONFLAG_USED equ (1 shl 0)

    SPWORDPRONUNCIATION struct
      pNextWordPronunciation POINTER ?
      eLexiconType SPLEXICONTYPE ?
      LangID WORD ?
      wPronunciationFlags WORD ?
      ePartOfSpeech SPPARTOFSPEECH ?
      szPronunciation SPPHONEID 1 dup (?)
    SPWORDPRONUNCIATION ends
    SPWORDPRONUNCIATIONLIST struct
      ulSize ULONG ?
      pvBuffer POINTER ?
      pFirstWordPronunciation POINTER ?
    SPWORDPRONUNCIATIONLIST ends
    SPWORD struct
      pNextWord POINTER ?
      LangID WORD ?
      wReserved WORD ?
      eWordType SPWORDTYPE ?
      pszWord LPWSTR ?
      pFirstWordPronunciation POINTER ?
    SPWORD ends
    SPWORDLIST struct
      ulSize ULONG ?
      pvBuffer POINTER ?
      pFirstWord POINTER ?
    SPWORDLIST ends
    externdef __MIDL_itf_sapi53_0000_0020_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_sapi53_0000_0020_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __ISpLexicon_INTERFACE_DEFINED__
      ifndef __ISpLexicon_INTERFACE_DEFINED__
      __ISpLexicon_INTERFACE_DEFINED__ equ <>
      endif
      externdef IID_ISpLexicon:IID
      ;[...]
      COM_INTERFACE_BEG ISpLexicon, IUnknown, <DA41A7C2-5383-4DB2-916B-6C1719E3DB58>
        COM_MTD_STD GetPronunciations, LPCWSTR, WORD, DWORD, ptr SPWORDPRONUNCIATIONLIST
        COM_MTD_STD AddPronunciation, LPCWSTR, WORD, SPPARTOFSPEECH, PCSPPHONEID
        COM_MTD_STD RemovePronunciation, LPCWSTR, WORD, SPPARTOFSPEECH, PCSPPHONEID
        COM_MTD_STD GetGeneration, ptr DWORD
        COM_MTD_STD GetGenerationChange, DWORD, ptr DWORD, ptr SPWORDLIST
        COM_MTD_STD GetWords, DWORD, ptr DWORD, ptr DWORD, ptr SPWORDLIST
      COM_INTERFACE_END
    endif
    ifndef __ISpContainerLexicon_INTERFACE_DEFINED__
      ifndef __ISpContainerLexicon_INTERFACE_DEFINED__
      __ISpContainerLexicon_INTERFACE_DEFINED__ equ <>
      endif
      externdef IID_ISpContainerLexicon:IID
      ;[...]
      COM_INTERFACE_BEG ISpContainerLexicon, ISpLexicon, <8565572F-C094-41CC-B56E-10BD9C3FF044>
        COM_MTD_STD AddLexicon, ptr ISpLexicon, DWORD
      COM_INTERFACE_END
    endif
    SPSHORTCUTTYPE typedef SDWORD
    SPSHT_NotOverriden equ -1
    SPSHT_Unknown equ 0
    SPSHT_EMAIL equ 1000h
    SPSHT_OTHER equ 2000h
    SPPS_RESERVED1 equ 3000h
    SPPS_RESERVED2 equ 4000h
    SPPS_RESERVED3 equ 5000h
    SPPS_RESERVED4 equ 0f000h

    SPSHORTCUTPAIR struct
      pNextSHORTCUTPAIR POINTER ?
      LangID WORD ?
      shType SPSHORTCUTTYPE ?
      pszDisplay LPWSTR ?
      pszSpoken LPWSTR ?
    SPSHORTCUTPAIR ends
    SPSHORTCUTPAIRLIST struct
      ulSize ULONG ?
      pvBuffer POINTER ?
      pFirstShortcutPair POINTER ?
    SPSHORTCUTPAIRLIST ends
    externdef __MIDL_itf_sapi53_0000_0022_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_sapi53_0000_0022_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __ISpShortcut_INTERFACE_DEFINED__
      ifndef __ISpShortcut_INTERFACE_DEFINED__
      __ISpShortcut_INTERFACE_DEFINED__ equ <>
      endif
      externdef IID_ISpShortcut:IID
      ;[...]
      COM_INTERFACE_BEG ISpShortcut, IUnknown, <3DF681E2-EA56-11D9-8BDE-F66BAD1E3F3A>
        COM_MTD_STD AddShortcut, LPCWSTR, WORD, LPCWSTR, SPSHORTCUTTYPE
        COM_MTD_STD RemoveShortcut, LPCWSTR, WORD, LPCWSTR, SPSHORTCUTTYPE
        COM_MTD_STD GetShortcuts, WORD, ptr SPSHORTCUTPAIRLIST
        COM_MTD_STD GetGeneration, ptr DWORD
        COM_MTD_STD GetWordsFromGenerationChange, ptr DWORD, ptr SPWORDLIST
        COM_MTD_STD GetWords, ptr DWORD, ptr DWORD, ptr SPWORDLIST
        COM_MTD_STD GetShortcutsForGeneration, ptr DWORD, ptr DWORD, ptr SPSHORTCUTPAIRLIST
        COM_MTD_STD GetGenerationChange, ptr DWORD, ptr SPSHORTCUTPAIRLIST
      COM_INTERFACE_END
    endif
    ifndef __ISpPhoneConverter_INTERFACE_DEFINED__
      ifndef __ISpPhoneConverter_INTERFACE_DEFINED__
      __ISpPhoneConverter_INTERFACE_DEFINED__ equ <>
      endif
      externdef IID_ISpPhoneConverter:IID
      ;[...]
      COM_INTERFACE_BEG ISpPhoneConverter, ISpObjectWithToken, <8445C581-0CAC-4A38-ABFE-9B2CE2826455>
        COM_MTD_STD PhoneToId, LPCWSTR, ptr SPPHONEID
        COM_MTD_STD IdToPhone, PCSPPHONEID, ptr WCHAR
      COM_INTERFACE_END
    endif
    ifndef __ISpPhoneticAlphabetConverter_INTERFACE_DEFINED__
      ifndef __ISpPhoneticAlphabetConverter_INTERFACE_DEFINED__
      __ISpPhoneticAlphabetConverter_INTERFACE_DEFINED__ equ <>
      endif
      externdef IID_ISpPhoneticAlphabetConverter:IID
      ;[...]
      COM_INTERFACE_BEG ISpPhoneticAlphabetConverter, IUnknown, <133ADCD4-19B4-4020-9FDC-842E78253B17>
        COM_MTD_STD GetLangId, ptr WORD
        COM_MTD_STD SetLangId, WORD
        COM_MTD_STD SAPI2UPS, ptr SPPHONEID, ptr SPPHONEID, DWORD
        COM_MTD_STD UPS2SAPI, ptr SPPHONEID, ptr SPPHONEID, DWORD
        COM_MTD_STD GetMaxConvertLength, DWORD, BOOL, ptr DWORD
      COM_INTERFACE_END
    endif
    ifndef __ISpPhoneticAlphabetSelection_INTERFACE_DEFINED__
      ifndef __ISpPhoneticAlphabetSelection_INTERFACE_DEFINED__
      __ISpPhoneticAlphabetSelection_INTERFACE_DEFINED__ equ <>
      endif
      externdef IID_ISpPhoneticAlphabetSelection:IID
      ;[...]
      COM_INTERFACE_BEG ISpPhoneticAlphabetSelection, IUnknown, <B2745EFD-42CE-48ca-81F1-A96E02538A90>
        COM_MTD_STD IsAlphabetUPS, ptr BOOL
        COM_MTD_STD SetAlphabetToUPS, BOOL
      COM_INTERFACE_END
    endif
    SPVPITCH struct
      MiddleAdj SDWORD ?
      RangeAdj SDWORD ?
    SPVPITCH ends
    SPVACTIONS typedef SDWORD
    SPVA_Speak equ 0
    SPVA_Silence equ (SPVA_Speak + 1)
    SPVA_Pronounce equ (SPVA_Silence + 1)
    SPVA_Bookmark equ (SPVA_Pronounce + 1)
    SPVA_SpellOut equ (SPVA_Bookmark + 1)
    SPVA_Section equ (SPVA_SpellOut + 1)
    SPVA_ParseUnknownTag equ (SPVA_Section + 1)

    SPVCONTEXT struct
      pCategory LPCWSTR ?
      pBefore LPCWSTR ?
      pAfter LPCWSTR ?
    SPVCONTEXT ends
    SPVSTATE struct
      eAction SPVACTIONS ?
      LangID WORD ?
      wReserved WORD ?
      EmphAdj SDWORD ?
      RateAdj SDWORD ?
      Volume ULONG ?
      PitchAdj SPVPITCH <>
      SilenceMSecs ULONG ?
      pPhoneIds POINTER ?
      ePartOfSpeech SPPARTOFSPEECH ?
      Context SPVCONTEXT <>
    SPVSTATE ends
    SPRUNSTATE typedef SDWORD
    SPRS_DONE equ (1 shl 0)
    SPRS_IS_SPEAKING equ (1 shl 1)

    SPVLIMITS typedef SDWORD
    SPMIN_VOLUME equ 0
    SPMAX_VOLUME equ 100
    SPMIN_RATE equ -10
    SPMAX_RATE equ 10

    SPVPRIORITY typedef SDWORD
    SPVPRI_NORMAL equ 0
    SPVPRI_ALERT equ (1 shl 0)
    SPVPRI_OVER equ (1 shl 1)

    SPVOICESTATUS struct
      ulCurrentStream ULONG ?
      ulLastStreamQueued ULONG ?
      hrLastResult HRESULT ?
      dwRunningState DWORD ?
      ulInputWordPos ULONG ?
      ulInputWordLen ULONG ?
      ulInputSentPos ULONG ?
      ulInputSentLen ULONG ?
      lBookmarkId LONG ?
      PhonemeId SPPHONEID ?
      VisemeId SPVISEMES ?
      dwReserved1 DWORD ?
      dwReserved2 DWORD ?
    SPVOICESTATUS ends
    SPEAKFLAGS typedef SDWORD
    SPF_DEFAULT equ 0
    SPF_ASYNC equ (1 shl 0)
    SPF_PURGEBEFORESPEAK equ (1 shl 1)
    SPF_IS_FILENAME equ (1 shl 2)
    SPF_IS_XML equ (1 shl 3)
    SPF_IS_NOT_XML equ (1 shl 4)
    SPF_PERSIST_XML equ (1 shl 5)
    SPF_NLP_SPEAK_PUNC equ (1 shl 6)
    SPF_PARSE_SAPI equ (1 shl 7)
    SPF_PARSE_SSML equ (1 shl 8)
    SPF_PARSE_AUTODETECT equ 0
    SPF_NLP_MASK equ SPF_NLP_SPEAK_PUNC
    SPF_PARSE_MASK equ (SPF_PARSE_SAPI or SPF_PARSE_SSML)
    SPF_VOICE_MASK equ (((((((SPF_ASYNC or SPF_PURGEBEFORESPEAK) or SPF_IS_FILENAME) or SPF_IS_XML) or SPF_IS_NOT_XML) or SPF_NLP_MASK) or SPF_PERSIST_XML) or SPF_PARSE_MASK)
    SPF_UNUSED_FLAGS equ not SPF_VOICE_MASK

    externdef __MIDL_itf_sapi53_0000_0026_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_sapi53_0000_0026_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __ISpVoice_INTERFACE_DEFINED__
      ifndef __ISpVoice_INTERFACE_DEFINED__
      __ISpVoice_INTERFACE_DEFINED__ equ <>
      endif
      externdef IID_ISpVoice:IID
      ;[...]
      COM_INTERFACE_BEG ISpVoice, ISpEventSource, <6C44DF74-72B9-4992-A1EC-EF996E0422D4>
        COM_MTD_STD SetOutput, ptr IUnknown, BOOL
        COM_MTD_STD GetOutputObjectToken, ptr ptr ISpObjectToken
        COM_MTD_STD GetOutputStream, ptr ptr ISpStreamFormat
        COM_MTD_STD Pause
        COM_MTD_STD Resume
        COM_MTD_STD SetVoice, ptr ISpObjectToken
        COM_MTD_STD GetVoice, ptr ptr ISpObjectToken
        COM_MTD_STD Speak, LPCWSTR, DWORD, ptr ULONG
        COM_MTD_STD SpeakStream, ptr IStream, DWORD, ptr ULONG
        COM_MTD_STD GetStatus, ptr SPVOICESTATUS, ptr LPWSTR
        COM_MTD_STD Skip, LPCWSTR, SDWORD, ptr ULONG
        COM_MTD_STD SetPriority, SPVPRIORITY
        COM_MTD_STD GetPriority, ptr SPVPRIORITY
        COM_MTD_STD SetAlertBoundary, SPEVENTENUM
        COM_MTD_STD GetAlertBoundary, ptr SPEVENTENUM
        COM_MTD_STD SetRate, SDWORD
        COM_MTD_STD GetRate, ptr SDWORD
        COM_MTD_STD SetVolume, USHORT
        COM_MTD_STD GetVolume, ptr USHORT
        COM_MTD_STD WaitUntilDone, ULONG
        COM_MTD_STD SetSyncSpeakTimeout, ULONG
        COM_MTD_STD GetSyncSpeakTimeout, ptr ULONG
        COM_MTD_STD SpeakCompleteEvent
        COM_MTD_STD IsUISupported, LPCWSTR, ptr, ULONG, ptr BOOL
        COM_MTD_STD DisplayUI, HWND, LPCWSTR, LPCWSTR, ptr, ULONG
      COM_INTERFACE_END
    endif
    ifndef __ISpPhrase_INTERFACE_DEFINED__
      ifndef __ISpPhrase_INTERFACE_DEFINED__
      __ISpPhrase_INTERFACE_DEFINED__ equ <>
      endif
      externdef IID_ISpPhrase:IID
      ;[...]
      COM_INTERFACE_BEG ISpPhrase, IUnknown, <1A5C0354-B621-4b5a-8791-D306ED379E53>
        COM_MTD_STD GetPhrase, ptr ptr SPPHRASE
        COM_MTD_STD GetSerializedPhrase, ptr ptr SPSERIALIZEDPHRASE
        COM_MTD_STD GetText, ULONG, ULONG, BOOL, ptr LPWSTR, ptr BYTE
        COM_MTD_STD Discard, DWORD
      COM_INTERFACE_END
    endif
    ifndef __ISpPhraseAlt_INTERFACE_DEFINED__
      ifndef __ISpPhraseAlt_INTERFACE_DEFINED__
      __ISpPhraseAlt_INTERFACE_DEFINED__ equ <>
      endif
      externdef IID_ISpPhraseAlt:IID
      ;[...]
      COM_INTERFACE_BEG ISpPhraseAlt, ISpPhrase, <8FCEBC98-4E49-4067-9C6C-D86A0E092E3D>
        COM_MTD_STD GetAltInfo, ptr ptr ISpPhrase, ptr ULONG, ptr ULONG, ptr ULONG
        COM_MTD_STD Commit
      COM_INTERFACE_END
    endif
    SPXMLRESULTOPTIONS typedef SDWORD
    SPXRO_SML equ 0
    SPXRO_Alternates_SML equ 1

    externdef __MIDL_itf_sapi53_0000_0029_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_sapi53_0000_0029_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __ISpPhrase2_INTERFACE_DEFINED__
      ifndef __ISpPhrase2_INTERFACE_DEFINED__
      __ISpPhrase2_INTERFACE_DEFINED__ equ <>
      endif
      externdef IID_ISpPhrase2:IID
      ;[...]
      COM_INTERFACE_BEG ISpPhrase2, ISpPhrase, <F264DA52-E457-4696-B856-A737B717AF79>
        COM_MTD_STD GetXMLResult, ptr LPWSTR, SPXMLRESULTOPTIONS
        COM_MTD_STD GetXMLErrorInfo, ptr SPSEMANTICERRORINFO
        COM_MTD_STD GetAudio, ULONG, ULONG, ptr ptr ISpStreamFormat
      COM_INTERFACE_END
    endif
    SPRECORESULTTIMES struct
      ftStreamTime FILETIME <>
      ullLength ULONGLONG ?
      dwTickCount DWORD ?
      ullStart ULONGLONG ?
    SPRECORESULTTIMES ends
    SPSERIALIZEDRESULT struct
      ulSerializedSize ULONG ?
    SPSERIALIZEDRESULT ends
    externdef __MIDL_itf_sapi53_0000_0030_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_sapi53_0000_0030_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __ISpRecoResult_INTERFACE_DEFINED__
      ifndef __ISpRecoResult_INTERFACE_DEFINED__
      __ISpRecoResult_INTERFACE_DEFINED__ equ <>
      endif
      externdef IID_ISpRecoResult:IID
      ;[...]
      COM_INTERFACE_BEG ISpRecoResult, ISpPhrase, <20B053BE-E235-43cd-9A2A-8D17A48B7842>
        COM_MTD_STD GetResultTimes, ptr SPRECORESULTTIMES
        COM_MTD_STD GetAlternates, ULONG, ULONG, ULONG, ptr ptr ISpPhraseAlt, ptr ULONG
        COM_MTD_STD GetAudio, ULONG, ULONG, ptr ptr ISpStreamFormat
        COM_MTD_STD SpeakAudio, ULONG, ULONG, DWORD, ptr ULONG
        COM_MTD_STD Serialize, ptr ptr SPSERIALIZEDRESULT
        COM_MTD_STD ScaleAudio, ptr GUID, ptr WAVEFORMATEX
        COM_MTD_STD GetRecoContext, ptr ptr ISpRecoContext
      COM_INTERFACE_END
    endif
    SPCOMMITFLAGS typedef SDWORD
    SPCF_NONE equ 0
    SPCF_ADD_TO_USER_LEXICON equ (1 shl 0)
    SPCF_DEFINITE_CORRECTION equ (1 shl 1)

    externdef __MIDL_itf_sapi53_0000_0031_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_sapi53_0000_0031_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __ISpRecoResult2_INTERFACE_DEFINED__
      ifndef __ISpRecoResult2_INTERFACE_DEFINED__
      __ISpRecoResult2_INTERFACE_DEFINED__ equ <>
      endif
      externdef IID_ISpRecoResult2:IID
      ;[...]
      COM_INTERFACE_BEG ISpRecoResult2, ISpRecoResult, <27CAC6C4-88F2-41f2-8817-0C95E59F1E6E>
        COM_MTD_STD CommitAlternate, ptr ISpPhraseAlt, ptr ptr ISpRecoResult
        COM_MTD_STD CommitText, ULONG, ULONG, LPCWSTR, DWORD
        COM_MTD_STD SetTextFeedback, LPCWSTR, BOOL
      COM_INTERFACE_END
    endif
    ifndef __ISpXMLRecoResult_INTERFACE_DEFINED__
      ifndef __ISpXMLRecoResult_INTERFACE_DEFINED__
      __ISpXMLRecoResult_INTERFACE_DEFINED__ equ <>
      endif
      externdef IID_ISpXMLRecoResult:IID
      ;[...]
      COM_INTERFACE_BEG ISpXMLRecoResult, ISpRecoResult, <AE39362B-45A8-4074-9B9E-CCF49AA2D0B6>
        COM_MTD_STD GetXMLResult, ptr LPWSTR, SPXMLRESULTOPTIONS
        COM_MTD_STD GetXMLErrorInfo, ptr SPSEMANTICERRORINFO
      COM_INTERFACE_END
    endif
    SPTEXTSELECTIONINFO struct
      ulStartActiveOffset ULONG ?
      cchActiveChars ULONG ?
      ulStartSelection ULONG ?
      cchSelection ULONG ?
    SPTEXTSELECTIONINFO ends
    tagSPTEXTSELECTIONINFO typedef SPTEXTSELECTIONINFO
    SPWORDPRONOUNCEABLE typedef SDWORD
    SPWP_UNKNOWN_WORD_UNPRONOUNCEABLE equ 0
    SPWP_UNKNOWN_WORD_PRONOUNCEABLE equ 1
    SPWP_KNOWN_WORD_PRONOUNCEABLE equ 2

    SPGRAMMARSTATE typedef SDWORD
    SPGS_DISABLED equ 0
    SPGS_ENABLED equ 1
    SPGS_EXCLUSIVE equ 3

    SPCONTEXTSTATE typedef SDWORD
    SPCS_DISABLED equ 0
    SPCS_ENABLED equ 1

    SPRULESTATE typedef SDWORD
    SPRS_INACTIVE equ 0
    SPRS_ACTIVE equ 1
    SPRS_ACTIVE_WITH_AUTO_PAUSE equ 3
    SPRS_ACTIVE_USER_DELIMITED equ 4

    ifndef SP_STREAMPOS_ASAP
    SP_STREAMPOS_ASAP equ (0)
    endif
    ifndef SP_STREAMPOS_REALTIME
    SP_STREAMPOS_REALTIME equ (- 1)
    endif
    ifndef SPRULETRANS_TEXTBUFFER
    SPRULETRANS_TEXTBUFFER equ (- 1)
    endif
    ifndef SPRULETRANS_WILDCARD
    SPRULETRANS_WILDCARD equ (- 2)
    endif
    ifndef SPRULETRANS_DICTATION
    SPRULETRANS_DICTATION equ (- 3)
    endif
    SPGRAMMARWORDTYPE typedef SDWORD
    SPWT_DISPLAY equ 0
    SPWT_LEXICAL equ (SPWT_DISPLAY + 1)
    SPWT_PRONUNCIATION equ (SPWT_LEXICAL + 1)
    SPWT_LEXICAL_NO_SPECIAL_CHARS equ (SPWT_PRONUNCIATION + 1)

    SPPROPERTYINFO struct
      pszName LPCWSTR ?
      ulId ULONG ?
      pszValue LPCWSTR ?
      vValue VARIANT <>
    SPPROPERTYINFO ends
    tagSPPROPERTYINFO typedef SPPROPERTYINFO
    SPCFGRULEATTRIBUTES typedef SDWORD
    SPRAF_TopLevel equ (1 shl 0)
    SPRAF_Active equ (1 shl 1)
    SPRAF_Export equ (1 shl 2)
    SPRAF_Import equ (1 shl 3)
    SPRAF_Interpreter equ (1 shl 4)
    SPRAF_Dynamic equ (1 shl 5)
    SPRAF_Root equ (1 shl 6)
    SPRAF_AutoPause equ (1 shl 16)
    SPRAF_UserDelimited equ (1 shl 17)

    externdef __MIDL_itf_sapi53_0000_0033_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_sapi53_0000_0033_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __ISpGrammarBuilder_INTERFACE_DEFINED__
      ifndef __ISpGrammarBuilder_INTERFACE_DEFINED__
      __ISpGrammarBuilder_INTERFACE_DEFINED__ equ <>
      endif
      externdef IID_ISpGrammarBuilder:IID
      ;[...]
      COM_INTERFACE_BEG ISpGrammarBuilder, IUnknown, <8137828F-591A-4A42-BE58-49EA7EBAAC68>
        COM_MTD_STD ResetGrammar, WORD
        COM_MTD_STD GetRule, LPCWSTR, DWORD, DWORD, BOOL, ptr SPSTATEHANDLE
        COM_MTD_STD ClearRule, SPSTATEHANDLE
        COM_MTD_STD CreateNewState, SPSTATEHANDLE, ptr SPSTATEHANDLE
        COM_MTD_STD AddWordTransition, SPSTATEHANDLE, SPSTATEHANDLE, LPCWSTR, LPCWSTR, SPGRAMMARWORDTYPE, REAL4, ptr SPPROPERTYINFO
        COM_MTD_STD AddRuleTransition, SPSTATEHANDLE, SPSTATEHANDLE, SPSTATEHANDLE, REAL4, ptr SPPROPERTYINFO
        COM_MTD_STD AddResource, SPSTATEHANDLE, LPCWSTR, LPCWSTR
        COM_MTD_STD Commit, DWORD
      COM_INTERFACE_END
    endif
    SPLOADOPTIONS typedef SDWORD
    SPLO_STATIC equ 0
    SPLO_DYNAMIC equ 1

    externdef __MIDL_itf_sapi53_0000_0034_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_sapi53_0000_0034_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __ISpRecoGrammar_INTERFACE_DEFINED__
      ifndef __ISpRecoGrammar_INTERFACE_DEFINED__
      __ISpRecoGrammar_INTERFACE_DEFINED__ equ <>
      endif
      externdef IID_ISpRecoGrammar:IID
      ;[...]
      COM_INTERFACE_BEG ISpRecoGrammar, ISpGrammarBuilder, <2177DB29-7F45-47D0-8554-067E91C80502>
        COM_MTD_STD GetGrammarId, ptr ULONGLONG
        COM_MTD_STD GetRecoContext, ptr ptr ISpRecoContext
        COM_MTD_STD LoadCmdFromFile, LPCWSTR, SPLOADOPTIONS
        COM_MTD_STD LoadCmdFromObject, REFCLSID, LPCWSTR, SPLOADOPTIONS
        COM_MTD_STD LoadCmdFromResource, HMODULE, LPCWSTR, LPCWSTR, WORD, SPLOADOPTIONS
        COM_MTD_STD LoadCmdFromMemory, ptr SPBINARYGRAMMAR, SPLOADOPTIONS
        COM_MTD_STD LoadCmdFromProprietaryGrammar, REFGUID, LPCWSTR, ptr, ULONG, SPLOADOPTIONS
        COM_MTD_STD SetRuleState, LPCWSTR, ptr, SPRULESTATE
        COM_MTD_STD SetRuleIdState, ULONG, SPRULESTATE
        COM_MTD_STD LoadDictation, LPCWSTR, SPLOADOPTIONS
        COM_MTD_STD UnloadDictation
        COM_MTD_STD SetDictationState, SPRULESTATE
        COM_MTD_STD SetWordSequenceData, ptr WCHAR, ULONG, ptr SPTEXTSELECTIONINFO
        COM_MTD_STD SetTextSelection, ptr SPTEXTSELECTIONINFO
        COM_MTD_STD IsPronounceable, LPCWSTR, ptr SPWORDPRONOUNCEABLE
        COM_MTD_STD SetGrammarState, SPGRAMMARSTATE
        COM_MTD_STD SaveCmd, ptr IStream, ptr LPWSTR
        COM_MTD_STD GetGrammarState, ptr SPGRAMMARSTATE
      COM_INTERFACE_END
    endif
    SPMATCHINGMODE typedef SDWORD
    AllWords equ 0
    Subsequence equ 1
    OrderedSubset equ 3
    SubsequenceContentRequired equ 5
    OrderedSubsetContentRequired equ 7

    PHONETICALPHABET typedef SDWORD
    PA_Ipa equ 0
    PA_Ups equ 1
    PA_Sapi equ 2

    externdef __MIDL_itf_sapi53_0000_0035_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_sapi53_0000_0035_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __ISpGrammarBuilder2_INTERFACE_DEFINED__
      ifndef __ISpGrammarBuilder2_INTERFACE_DEFINED__
      __ISpGrammarBuilder2_INTERFACE_DEFINED__ equ <>
      endif
      externdef IID_ISpGrammarBuilder2:IID
      ;[...]
      COM_INTERFACE_BEG ISpGrammarBuilder2, IUnknown, <8AB10026-20CC-4b20-8C22-A49C9BA78F60>
        COM_MTD_STD AddTextSubset, SPSTATEHANDLE, SPSTATEHANDLE, LPCWSTR, SPMATCHINGMODE
        COM_MTD_STD SetPhoneticAlphabet, PHONETICALPHABET
      COM_INTERFACE_END
    endif
    ifndef SPRP_NORMAL
    SPRP_NORMAL equ 0
    endif
    externdef __MIDL_itf_sapi53_0000_0036_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_sapi53_0000_0036_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __ISpRecoGrammar2_INTERFACE_DEFINED__
      ifndef __ISpRecoGrammar2_INTERFACE_DEFINED__
      __ISpRecoGrammar2_INTERFACE_DEFINED__ equ <>
      endif
      externdef IID_ISpRecoGrammar2:IID
      ;[...]
      COM_INTERFACE_BEG ISpRecoGrammar2, IUnknown, <4B37BC9E-9ED6-44a3-93D3-18F022B79EC3>
        COM_MTD_STD GetRules, ptr ptr SPRULE, ptr UINT
        COM_MTD_STD LoadCmdFromFile2, LPCWSTR, SPLOADOPTIONS, LPCWSTR, LPCWSTR
        COM_MTD_STD LoadCmdFromMemory2, ptr SPBINARYGRAMMAR, SPLOADOPTIONS, LPCWSTR, LPCWSTR
        COM_MTD_STD SetRulePriority, LPCWSTR, ULONG, SDWORD
        COM_MTD_STD SetRuleWeight, LPCWSTR, ULONG, REAL4
        COM_MTD_STD SetDictationWeight, REAL4
        COM_MTD_STD SetGrammarLoader, ptr ISpeechResourceLoader
        COM_MTD_STD SetSMLSecurityManager, ptr IInternetSecurityManager
      COM_INTERFACE_END
    endif
    ifndef __ISpeechResourceLoader_INTERFACE_DEFINED__
      ifndef __ISpeechResourceLoader_INTERFACE_DEFINED__
      __ISpeechResourceLoader_INTERFACE_DEFINED__ equ <>
      endif
      externdef IID_ISpeechResourceLoader:IID
      ;[...]
      COM_INTERFACE_BEG ISpeechResourceLoader, IDispatch, <B9AC5783-FCD0-4b21-B119-B4F8DA8FD2C3>
        COM_MTD_STD LoadResource, BSTR, VARIANT_BOOL, ptr ptr IUnknown, ptr BSTR, ptr VARIANT_BOOL, ptr BSTR
        COM_MTD_STD GetLocalCopy, BSTR, ptr BSTR, ptr BSTR, ptr BSTR
        COM_MTD_STD ReleaseLocalCopy, BSTR
      COM_INTERFACE_END
    endif
    SPRECOCONTEXTSTATUS struct
      eInterference SPINTERFERENCE ?
      szRequestTypeOfUI WCHAR 255 dup (?)
      dwReserved1 DWORD ?
      dwReserved2 DWORD ?
    SPRECOCONTEXTSTATUS ends
    SPBOOKMARKOPTIONS typedef SDWORD
    SPBO_NONE equ 0
    SPBO_PAUSE equ (1 shl 0)
    SPBO_AHEAD equ (1 shl 1)
    SPBO_TIME_UNITS equ (1 shl 2)

    SPAUDIOOPTIONS typedef SDWORD
    SPAO_NONE equ 0
    SPAO_RETAIN_AUDIO equ (1 shl 0)

    externdef __MIDL_itf_sapi53_0000_0038_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_sapi53_0000_0038_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __ISpRecoContext_INTERFACE_DEFINED__
      ifndef __ISpRecoContext_INTERFACE_DEFINED__
      __ISpRecoContext_INTERFACE_DEFINED__ equ <>
      endif
      externdef IID_ISpRecoContext:IID
      ;[...]
      COM_INTERFACE_BEG ISpRecoContext, ISpEventSource, <F740A62F-7C15-489E-8234-940A33D9272D>
        COM_MTD_STD GetRecognizer, ptr ptr ISpRecognizer
        COM_MTD_STD CreateGrammar, ULONGLONG, ptr ptr ISpRecoGrammar
        COM_MTD_STD GetStatus, ptr SPRECOCONTEXTSTATUS
        COM_MTD_STD GetMaxAlternates, ptr ULONG
        COM_MTD_STD SetMaxAlternates, ULONG
        COM_MTD_STD SetAudioOptions, SPAUDIOOPTIONS, ptr GUID, ptr WAVEFORMATEX
        COM_MTD_STD GetAudioOptions, ptr SPAUDIOOPTIONS, ptr GUID, ptr ptr WAVEFORMATEX
        COM_MTD_STD DeserializeResult, ptr SPSERIALIZEDRESULT, ptr ptr ISpRecoResult
        COM_MTD_STD Bookmark, SPBOOKMARKOPTIONS, ULONGLONG, LPARAM
        COM_MTD_STD SetAdaptationData, LPCWSTR, ULONG
        COM_MTD_STD Pause, DWORD
        COM_MTD_STD Resume, DWORD
        COM_MTD_STD SetVoice, ptr ISpVoice, BOOL
        COM_MTD_STD GetVoice, ptr ptr ISpVoice
        COM_MTD_STD SetVoicePurgeEvent, ULONGLONG
        COM_MTD_STD GetVoicePurgeEvent, ptr ULONGLONG
        COM_MTD_STD SetContextState, SPCONTEXTSTATE
        COM_MTD_STD GetContextState, ptr SPCONTEXTSTATE
      COM_INTERFACE_END
    endif
    SPGRAMMAROPTIONS typedef SDWORD
    SPGO_SAPI equ 1h
    SPGO_SRGS equ 2h
    SPGO_UPS equ 4h
    SPGO_SRGS_MS_SCRIPT equ 8h
    SPGO_SRGS_W3C_SCRIPT equ 100h
    SPGO_SRGS_STG_SCRIPT equ 200h
    SPGO_SRGS_SCRIPT equ (((SPGO_SRGS or SPGO_SRGS_MS_SCRIPT) or SPGO_SRGS_W3C_SCRIPT) or SPGO_SRGS_STG_SCRIPT)
    SPGO_FILE equ 10h
    SPGO_HTTP equ 20h
    SPGO_RES equ 40h
    SPGO_OBJECT equ 80h
    SPGO_DEFAULT equ 3fbh
    SPGO_ALL equ 3ffh

    SPADAPTATIONSETTINGS typedef SDWORD
    SPADS_Default equ 0
    SPADS_CurrentRecognizer equ 1h
    SPADS_RecoProfile equ 2h
    SPADS_Immediate equ 4h
    SPADS_Reset equ 8h
    SPADS_HighVolumeDataSource equ 10h

    SPADAPTATIONRELEVANCE typedef SDWORD
    SPAR_Unknown equ 0
    SPAR_Low equ 1
    SPAR_Medium equ 2
    SPAR_High equ 3

    externdef __MIDL_itf_sapi53_0000_0039_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_sapi53_0000_0039_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __ISpRecoContext2_INTERFACE_DEFINED__
      ifndef __ISpRecoContext2_INTERFACE_DEFINED__
      __ISpRecoContext2_INTERFACE_DEFINED__ equ <>
      endif
      externdef IID_ISpRecoContext2:IID
      ;[...]
      COM_INTERFACE_BEG ISpRecoContext2, IUnknown, <BEAD311C-52FF-437f-9464-6B21054CA73D>
        COM_MTD_STD SetGrammarOptions, DWORD
        COM_MTD_STD GetGrammarOptions, ptr DWORD
        COM_MTD_STD SetAdaptationData2, LPCWSTR, ULONG, LPCWSTR, DWORD, SPADAPTATIONRELEVANCE
      COM_INTERFACE_END
    endif
    ifndef __ISpProperties_INTERFACE_DEFINED__
      ifndef __ISpProperties_INTERFACE_DEFINED__
      __ISpProperties_INTERFACE_DEFINED__ equ <>
      endif
      externdef IID_ISpProperties:IID
      ;[...]
      COM_INTERFACE_BEG ISpProperties, IUnknown, <5B4FB971-B115-4DE1-AD97-E482E3BF6EE4>
        COM_MTD_STD SetPropertyNum, LPCWSTR, LONG
        COM_MTD_STD GetPropertyNum, LPCWSTR, ptr LONG
        COM_MTD_STD SetPropertyString, LPCWSTR, LPCWSTR
        COM_MTD_STD GetPropertyString, LPCWSTR, ptr LPWSTR
      COM_INTERFACE_END
    endif
    ifndef SP_MAX_LANGIDS
    SP_MAX_LANGIDS equ (20)
    endif
    SPRECOGNIZERSTATUS struct
      AudioStatus SPAUDIOSTATUS <>
      ullRecognitionStreamPos ULONGLONG ?
      ulStreamNumber ULONG ?
      ulNumActive ULONG ?
      clsidEngine CLSID <>
      cLangIDs ULONG ?
      aLangID WORD 20 dup (?)
      ullRecognitionStreamTime ULONGLONG ?
    SPRECOGNIZERSTATUS ends
    SPSTREAMFORMATTYPE typedef SDWORD
    SPWF_INPUT equ 0
    SPWF_SRENGINE equ (SPWF_INPUT + 1)
    SPWAVEFORMATTYPE typedef SPSTREAMFORMATTYPE

    SPRECOSTATE typedef SDWORD
    SPRST_INACTIVE equ 0
    SPRST_ACTIVE equ (SPRST_INACTIVE + 1)
    SPRST_ACTIVE_ALWAYS equ (SPRST_ACTIVE + 1)
    SPRST_INACTIVE_WITH_PURGE equ (SPRST_ACTIVE_ALWAYS + 1)
    SPRST_NUM_STATES equ (SPRST_INACTIVE_WITH_PURGE + 1)

    externdef __MIDL_itf_sapi53_0000_0041_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_sapi53_0000_0041_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __ISpRecognizer_INTERFACE_DEFINED__
      ifndef __ISpRecognizer_INTERFACE_DEFINED__
      __ISpRecognizer_INTERFACE_DEFINED__ equ <>
      endif
      externdef IID_ISpRecognizer:IID
      ;[...]
      COM_INTERFACE_BEG ISpRecognizer, ISpProperties, <C2B5F241-DAA0-4507-9E16-5A1EAA2B7A5C>
        COM_MTD_STD SetRecognizer, ptr ISpObjectToken
        COM_MTD_STD GetRecognizer, ptr ptr ISpObjectToken
        COM_MTD_STD SetInput, ptr IUnknown, BOOL
        COM_MTD_STD GetInputObjectToken, ptr ptr ISpObjectToken
        COM_MTD_STD GetInputStream, ptr ptr ISpStreamFormat
        COM_MTD_STD CreateRecoContext, ptr ptr ISpRecoContext
        COM_MTD_STD GetRecoProfile, ptr ptr ISpObjectToken
        COM_MTD_STD SetRecoProfile, ptr ISpObjectToken
        COM_MTD_STD IsSharedInstance
        COM_MTD_STD GetRecoState, ptr SPRECOSTATE
        COM_MTD_STD SetRecoState, SPRECOSTATE
        COM_MTD_STD GetStatus, ptr SPRECOGNIZERSTATUS
        COM_MTD_STD GetFormat, SPSTREAMFORMATTYPE, ptr GUID, ptr ptr WAVEFORMATEX
        COM_MTD_STD IsUISupported, LPCWSTR, ptr, ULONG, ptr BOOL
        COM_MTD_STD DisplayUI, HWND, LPCWSTR, LPCWSTR, ptr, ULONG
        COM_MTD_STD EmulateRecognition, ptr ISpPhrase
      COM_INTERFACE_END
    endif
    ifndef __ISpSerializeState_INTERFACE_DEFINED__
      ifndef __ISpSerializeState_INTERFACE_DEFINED__
      __ISpSerializeState_INTERFACE_DEFINED__ equ <>
      endif
      externdef IID_ISpSerializeState:IID
      ;[...]
      COM_INTERFACE_BEG ISpSerializeState, IUnknown, <21B501A0-0EC7-46c9-92C3-A2BC784C54B9>
        COM_MTD_STD GetSerializedState, ptr ptr BYTE, ptr ULONG, DWORD
        COM_MTD_STD SetSerializedState, ptr BYTE, ULONG, DWORD
      COM_INTERFACE_END
    endif
    ifndef __ISpRecognizer2_INTERFACE_DEFINED__
      ifndef __ISpRecognizer2_INTERFACE_DEFINED__
      __ISpRecognizer2_INTERFACE_DEFINED__ equ <>
      endif
      externdef IID_ISpRecognizer2:IID
      ;[...]
      COM_INTERFACE_BEG ISpRecognizer2, IUnknown, <8FC6D974-C81E-4098-93C5-0147F61ED4D3>
        COM_MTD_STD EmulateRecognitionEx, ptr ISpPhrase, DWORD
        COM_MTD_STD SetTrainingState, BOOL, BOOL
        COM_MTD_STD ResetAcousticModelAdaptation
      COM_INTERFACE_END
    endif
    SPNORMALIZATIONLIST struct
      ulSize ULONG ?
      ppszzNormalizedList POINTER ?
    SPNORMALIZATIONLIST ends
    externdef __MIDL_itf_sapi53_0000_0044_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_sapi53_0000_0044_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __ISpEnginePronunciation_INTERFACE_DEFINED__
      ifndef __ISpEnginePronunciation_INTERFACE_DEFINED__
      __ISpEnginePronunciation_INTERFACE_DEFINED__ equ <>
      endif
      externdef IID_ISpEnginePronunciation:IID
      ;[...]
      COM_INTERFACE_BEG ISpEnginePronunciation, IUnknown, <C360CE4B-76D1-4214-AD68-52657D5083DA>
        COM_MTD_STD Normalize, LPCWSTR, LPCWSTR, LPCWSTR, WORD, ptr SPNORMALIZATIONLIST
        COM_MTD_STD GetPronunciations, LPCWSTR, LPCWSTR, LPCWSTR, WORD, ptr SPWORDPRONUNCIATIONLIST
      COM_INTERFACE_END
    endif
    SPDISPLAYTOKEN struct
      pszLexical POINTER ?
      pszDisplay POINTER ?
      bDisplayAttributes BYTE ?
    SPDISPLAYTOKEN ends
    SPDISPLAYPHRASE struct
      ulNumTokens ULONG ?
      pTokens POINTER ?
    SPDISPLAYPHRASE ends
    externdef __MIDL_itf_sapi53_0000_0045_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_sapi53_0000_0045_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __ISpDisplayAlternates_INTERFACE_DEFINED__
      ifndef __ISpDisplayAlternates_INTERFACE_DEFINED__
      __ISpDisplayAlternates_INTERFACE_DEFINED__ equ <>
      endif
      externdef IID_ISpDisplayAlternates:IID
      ;[...]
      COM_INTERFACE_BEG ISpDisplayAlternates, IUnknown, <C8D7C7E2-0DDE-44b7-AFE3-B0C991FBEB5E>
        COM_MTD_STD GetDisplayAlternates, ptr SPDISPLAYPHRASE, ULONG, ptr ptr SPDISPLAYPHRASE, ptr ULONG
        COM_MTD_STD SetFullStopTrailSpace, ULONG
      COM_INTERFACE_END
    endif
    ifndef __SpeechLib_LIBRARY_DEFINED__
      ifndef __SpeechLib_LIBRARY_DEFINED__
      __SpeechLib_LIBRARY_DEFINED__ equ <>
      endif
      include winapifamily.inc
      if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP)
        SpeechLanguageId typedef SDWORD
        ifndef __SpeechStringConstants_MODULE_DEFINED__
        __SpeechStringConstants_MODULE_DEFINED__ equ <>
        endif
        DISPID_SpeechDataKey typedef SDWORD
        DISPID_SDKSetBinaryValue equ 1
        DISPID_SDKGetBinaryValue equ (DISPID_SDKSetBinaryValue + 1)
        DISPID_SDKSetStringValue equ (DISPID_SDKGetBinaryValue + 1)
        DISPID_SDKGetStringValue equ (DISPID_SDKSetStringValue + 1)
        DISPID_SDKSetLongValue equ (DISPID_SDKGetStringValue + 1)
        DISPID_SDKGetlongValue equ (DISPID_SDKSetLongValue + 1)
        DISPID_SDKOpenKey equ (DISPID_SDKGetlongValue + 1)
        DISPID_SDKCreateKey equ (DISPID_SDKOpenKey + 1)
        DISPID_SDKDeleteKey equ (DISPID_SDKCreateKey + 1)
        DISPID_SDKDeleteValue equ (DISPID_SDKDeleteKey + 1)
        DISPID_SDKEnumKeys equ (DISPID_SDKDeleteValue + 1)
        DISPID_SDKEnumValues equ (DISPID_SDKEnumKeys + 1)

        DISPID_SpeechObjectToken typedef SDWORD
        DISPID_SOTId equ 1
        DISPID_SOTDataKey equ (DISPID_SOTId + 1)
        DISPID_SOTCategory equ (DISPID_SOTDataKey + 1)
        DISPID_SOTGetDescription equ (DISPID_SOTCategory + 1)
        DISPID_SOTSetId equ (DISPID_SOTGetDescription + 1)
        DISPID_SOTGetAttribute equ (DISPID_SOTSetId + 1)
        DISPID_SOTCreateInstance equ (DISPID_SOTGetAttribute + 1)
        DISPID_SOTRemove equ (DISPID_SOTCreateInstance + 1)
        DISPID_SOTGetStorageFileName equ (DISPID_SOTRemove + 1)
        DISPID_SOTRemoveStorageFileName equ (DISPID_SOTGetStorageFileName + 1)
        DISPID_SOTIsUISupported equ (DISPID_SOTRemoveStorageFileName + 1)
        DISPID_SOTDisplayUI equ (DISPID_SOTIsUISupported + 1)
        DISPID_SOTMatchesAttributes equ (DISPID_SOTDisplayUI + 1)

        SpeechDataKeyLocation typedef SDWORD
        SDKLDefaultLocation equ SPDKL_DefaultLocation
        SDKLCurrentUser equ SPDKL_CurrentUser
        SDKLLocalMachine equ SPDKL_LocalMachine
        SDKLCurrentConfig equ SPDKL_CurrentConfig

        SpeechTokenContext typedef SDWORD
        STCInprocServer equ CLSCTX_INPROC_SERVER
        STCInprocHandler equ CLSCTX_INPROC_HANDLER
        STCLocalServer equ CLSCTX_LOCAL_SERVER
        STCRemoteServer equ CLSCTX_REMOTE_SERVER
        STCAll equ (((CLSCTX_INPROC_SERVER or CLSCTX_INPROC_HANDLER) or CLSCTX_LOCAL_SERVER) or CLSCTX_REMOTE_SERVER)

        SpeechTokenShellFolder typedef SDWORD
        STSF_AppData equ 1ah
        STSF_LocalAppData equ 1ch
        STSF_CommonAppData equ 23h
        STSF_FlagCreate equ 8000h

        DISPID_SpeechObjectTokens typedef SDWORD
        DISPID_SOTsCount equ 1
        DISPID_SOTsItem equ DISPID_VALUE
        DISPID_SOTs_NewEnum equ DISPID_NEWENUM

        DISPID_SpeechObjectTokenCategory typedef SDWORD
        DISPID_SOTCId equ 1
        DISPID_SOTCDefault equ (DISPID_SOTCId + 1)
        DISPID_SOTCSetId equ (DISPID_SOTCDefault + 1)
        DISPID_SOTCGetDataKey equ (DISPID_SOTCSetId + 1)
        DISPID_SOTCEnumerateTokens equ (DISPID_SOTCGetDataKey + 1)

        SpeechAudioFormatType typedef SDWORD
        SAFTDefault equ -1
        SAFTNoAssignedFormat equ 0
        SAFTText equ (SAFTNoAssignedFormat + 1)
        SAFTNonStandardFormat equ (SAFTText + 1)
        SAFTExtendedAudioFormat equ (SAFTNonStandardFormat + 1)
        SAFT8kHz8BitMono equ (SAFTExtendedAudioFormat + 1)
        SAFT8kHz8BitStereo equ (SAFT8kHz8BitMono + 1)
        SAFT8kHz16BitMono equ (SAFT8kHz8BitStereo + 1)
        SAFT8kHz16BitStereo equ (SAFT8kHz16BitMono + 1)
        SAFT11kHz8BitMono equ (SAFT8kHz16BitStereo + 1)
        SAFT11kHz8BitStereo equ (SAFT11kHz8BitMono + 1)
        SAFT11kHz16BitMono equ (SAFT11kHz8BitStereo + 1)
        SAFT11kHz16BitStereo equ (SAFT11kHz16BitMono + 1)
        SAFT12kHz8BitMono equ (SAFT11kHz16BitStereo + 1)
        SAFT12kHz8BitStereo equ (SAFT12kHz8BitMono + 1)
        SAFT12kHz16BitMono equ (SAFT12kHz8BitStereo + 1)
        SAFT12kHz16BitStereo equ (SAFT12kHz16BitMono + 1)
        SAFT16kHz8BitMono equ (SAFT12kHz16BitStereo + 1)
        SAFT16kHz8BitStereo equ (SAFT16kHz8BitMono + 1)
        SAFT16kHz16BitMono equ (SAFT16kHz8BitStereo + 1)
        SAFT16kHz16BitStereo equ (SAFT16kHz16BitMono + 1)
        SAFT22kHz8BitMono equ (SAFT16kHz16BitStereo + 1)
        SAFT22kHz8BitStereo equ (SAFT22kHz8BitMono + 1)
        SAFT22kHz16BitMono equ (SAFT22kHz8BitStereo + 1)
        SAFT22kHz16BitStereo equ (SAFT22kHz16BitMono + 1)
        SAFT24kHz8BitMono equ (SAFT22kHz16BitStereo + 1)
        SAFT24kHz8BitStereo equ (SAFT24kHz8BitMono + 1)
        SAFT24kHz16BitMono equ (SAFT24kHz8BitStereo + 1)
        SAFT24kHz16BitStereo equ (SAFT24kHz16BitMono + 1)
        SAFT32kHz8BitMono equ (SAFT24kHz16BitStereo + 1)
        SAFT32kHz8BitStereo equ (SAFT32kHz8BitMono + 1)
        SAFT32kHz16BitMono equ (SAFT32kHz8BitStereo + 1)
        SAFT32kHz16BitStereo equ (SAFT32kHz16BitMono + 1)
        SAFT44kHz8BitMono equ (SAFT32kHz16BitStereo + 1)
        SAFT44kHz8BitStereo equ (SAFT44kHz8BitMono + 1)
        SAFT44kHz16BitMono equ (SAFT44kHz8BitStereo + 1)
        SAFT44kHz16BitStereo equ (SAFT44kHz16BitMono + 1)
        SAFT48kHz8BitMono equ (SAFT44kHz16BitStereo + 1)
        SAFT48kHz8BitStereo equ (SAFT48kHz8BitMono + 1)
        SAFT48kHz16BitMono equ (SAFT48kHz8BitStereo + 1)
        SAFT48kHz16BitStereo equ (SAFT48kHz16BitMono + 1)
        SAFTTrueSpeech_8kHz1BitMono equ (SAFT48kHz16BitStereo + 1)
        SAFTCCITT_ALaw_8kHzMono equ (SAFTTrueSpeech_8kHz1BitMono + 1)
        SAFTCCITT_ALaw_8kHzStereo equ (SAFTCCITT_ALaw_8kHzMono + 1)
        SAFTCCITT_ALaw_11kHzMono equ (SAFTCCITT_ALaw_8kHzStereo + 1)
        SAFTCCITT_ALaw_11kHzStereo equ (SAFTCCITT_ALaw_11kHzMono + 1)
        SAFTCCITT_ALaw_22kHzMono equ (SAFTCCITT_ALaw_11kHzStereo + 1)
        SAFTCCITT_ALaw_22kHzStereo equ (SAFTCCITT_ALaw_22kHzMono + 1)
        SAFTCCITT_ALaw_44kHzMono equ (SAFTCCITT_ALaw_22kHzStereo + 1)
        SAFTCCITT_ALaw_44kHzStereo equ (SAFTCCITT_ALaw_44kHzMono + 1)
        SAFTCCITT_uLaw_8kHzMono equ (SAFTCCITT_ALaw_44kHzStereo + 1)
        SAFTCCITT_uLaw_8kHzStereo equ (SAFTCCITT_uLaw_8kHzMono + 1)
        SAFTCCITT_uLaw_11kHzMono equ (SAFTCCITT_uLaw_8kHzStereo + 1)
        SAFTCCITT_uLaw_11kHzStereo equ (SAFTCCITT_uLaw_11kHzMono + 1)
        SAFTCCITT_uLaw_22kHzMono equ (SAFTCCITT_uLaw_11kHzStereo + 1)
        SAFTCCITT_uLaw_22kHzStereo equ (SAFTCCITT_uLaw_22kHzMono + 1)
        SAFTCCITT_uLaw_44kHzMono equ (SAFTCCITT_uLaw_22kHzStereo + 1)
        SAFTCCITT_uLaw_44kHzStereo equ (SAFTCCITT_uLaw_44kHzMono + 1)
        SAFTADPCM_8kHzMono equ (SAFTCCITT_uLaw_44kHzStereo + 1)
        SAFTADPCM_8kHzStereo equ (SAFTADPCM_8kHzMono + 1)
        SAFTADPCM_11kHzMono equ (SAFTADPCM_8kHzStereo + 1)
        SAFTADPCM_11kHzStereo equ (SAFTADPCM_11kHzMono + 1)
        SAFTADPCM_22kHzMono equ (SAFTADPCM_11kHzStereo + 1)
        SAFTADPCM_22kHzStereo equ (SAFTADPCM_22kHzMono + 1)
        SAFTADPCM_44kHzMono equ (SAFTADPCM_22kHzStereo + 1)
        SAFTADPCM_44kHzStereo equ (SAFTADPCM_44kHzMono + 1)
        SAFTGSM610_8kHzMono equ (SAFTADPCM_44kHzStereo + 1)
        SAFTGSM610_11kHzMono equ (SAFTGSM610_8kHzMono + 1)
        SAFTGSM610_22kHzMono equ (SAFTGSM610_11kHzMono + 1)
        SAFTGSM610_44kHzMono equ (SAFTGSM610_22kHzMono + 1)

        DISPID_SpeechAudioFormat typedef SDWORD
        DISPID_SAFType equ 1
        DISPID_SAFGuid equ (DISPID_SAFType + 1)
        DISPID_SAFGetWaveFormatEx equ (DISPID_SAFGuid + 1)
        DISPID_SAFSetWaveFormatEx equ (DISPID_SAFGetWaveFormatEx + 1)

        DISPID_SpeechBaseStream typedef SDWORD
        DISPID_SBSFormat equ 1
        DISPID_SBSRead equ (DISPID_SBSFormat + 1)
        DISPID_SBSWrite equ (DISPID_SBSRead + 1)
        DISPID_SBSSeek equ (DISPID_SBSWrite + 1)

        SpeechStreamSeekPositionType typedef SDWORD
        SSSPTRelativeToStart equ STREAM_SEEK_SET
        SSSPTRelativeToCurrentPosition equ STREAM_SEEK_CUR
        SSSPTRelativeToEnd equ STREAM_SEEK_END

        DISPID_SpeechAudio typedef SDWORD
        DISPID_SAStatus equ 200
        DISPID_SABufferInfo equ (DISPID_SAStatus + 1)
        DISPID_SADefaultFormat equ (DISPID_SABufferInfo + 1)
        DISPID_SAVolume equ (DISPID_SADefaultFormat + 1)
        DISPID_SABufferNotifySize equ (DISPID_SAVolume + 1)
        DISPID_SAEventHandle equ (DISPID_SABufferNotifySize + 1)
        DISPID_SASetState equ (DISPID_SAEventHandle + 1)

        SpeechAudioState typedef SDWORD
        SASClosed equ SPAS_CLOSED
        SASStop equ SPAS_STOP
        SASPause equ SPAS_PAUSE
        SASRun equ SPAS_RUN

        DISPID_SpeechMMSysAudio typedef SDWORD
        DISPID_SMSADeviceId equ 300
        DISPID_SMSALineId equ (DISPID_SMSADeviceId + 1)
        DISPID_SMSAMMHandle equ (DISPID_SMSALineId + 1)

        DISPID_SpeechFileStream typedef SDWORD
        DISPID_SFSOpen equ 100
        DISPID_SFSClose equ (DISPID_SFSOpen + 1)

        SpeechStreamFileMode typedef SDWORD
        SSFMOpenForRead equ SPFM_OPEN_READONLY
        SSFMOpenReadWrite equ SPFM_OPEN_READWRITE
        SSFMCreate equ SPFM_CREATE
        SSFMCreateForWrite equ SPFM_CREATE_ALWAYS

        DISPID_SpeechCustomStream typedef SDWORD
        DISPID_SCSBaseStream equ 100

        DISPID_SpeechMemoryStream typedef SDWORD
        DISPID_SMSSetData equ 100
        DISPID_SMSGetData equ (DISPID_SMSSetData + 1)

        DISPID_SpeechAudioStatus typedef SDWORD
        DISPID_SASFreeBufferSpace equ 1
        DISPID_SASNonBlockingIO equ (DISPID_SASFreeBufferSpace + 1)
        DISPID_SASState equ (DISPID_SASNonBlockingIO + 1)
        DISPID_SASCurrentSeekPosition equ (DISPID_SASState + 1)
        DISPID_SASCurrentDevicePosition equ (DISPID_SASCurrentSeekPosition + 1)

        DISPID_SpeechAudioBufferInfo typedef SDWORD
        DISPID_SABIMinNotification equ 1
        DISPID_SABIBufferSize equ (DISPID_SABIMinNotification + 1)
        DISPID_SABIEventBias equ (DISPID_SABIBufferSize + 1)

        DISPID_SpeechWaveFormatEx typedef SDWORD
        DISPID_SWFEFormatTag equ 1
        DISPID_SWFEChannels equ (DISPID_SWFEFormatTag + 1)
        DISPID_SWFESamplesPerSec equ (DISPID_SWFEChannels + 1)
        DISPID_SWFEAvgBytesPerSec equ (DISPID_SWFESamplesPerSec + 1)
        DISPID_SWFEBlockAlign equ (DISPID_SWFEAvgBytesPerSec + 1)
        DISPID_SWFEBitsPerSample equ (DISPID_SWFEBlockAlign + 1)
        DISPID_SWFEExtraData equ (DISPID_SWFEBitsPerSample + 1)

        DISPID_SpeechVoice typedef SDWORD
        DISPID_SVStatus equ 1
        DISPID_SVVoice equ (DISPID_SVStatus + 1)
        DISPID_SVAudioOutput equ (DISPID_SVVoice + 1)
        DISPID_SVAudioOutputStream equ (DISPID_SVAudioOutput + 1)
        DISPID_SVRate equ (DISPID_SVAudioOutputStream + 1)
        DISPID_SVVolume equ (DISPID_SVRate + 1)
        DISPID_SVAllowAudioOuputFormatChangesOnNextSet equ (DISPID_SVVolume + 1)
        DISPID_SVEventInterests equ (DISPID_SVAllowAudioOuputFormatChangesOnNextSet + 1)
        DISPID_SVPriority equ (DISPID_SVEventInterests + 1)
        DISPID_SVAlertBoundary equ (DISPID_SVPriority + 1)
        DISPID_SVSyncronousSpeakTimeout equ (DISPID_SVAlertBoundary + 1)
        DISPID_SVSpeak equ (DISPID_SVSyncronousSpeakTimeout + 1)
        DISPID_SVSpeakStream equ (DISPID_SVSpeak + 1)
        DISPID_SVPause equ (DISPID_SVSpeakStream + 1)
        DISPID_SVResume equ (DISPID_SVPause + 1)
        DISPID_SVSkip equ (DISPID_SVResume + 1)
        DISPID_SVGetVoices equ (DISPID_SVSkip + 1)
        DISPID_SVGetAudioOutputs equ (DISPID_SVGetVoices + 1)
        DISPID_SVWaitUntilDone equ (DISPID_SVGetAudioOutputs + 1)
        DISPID_SVSpeakCompleteEvent equ (DISPID_SVWaitUntilDone + 1)
        DISPID_SVIsUISupported equ (DISPID_SVSpeakCompleteEvent + 1)
        DISPID_SVDisplayUI equ (DISPID_SVIsUISupported + 1)

        SpeechVoicePriority typedef SDWORD
        SVPNormal equ SPVPRI_NORMAL
        SVPAlert equ SPVPRI_ALERT
        SVPOver equ SPVPRI_OVER

        SpeechVoiceSpeakFlags typedef SDWORD
        SVSFDefault equ SPF_DEFAULT
        SVSFlagsAsync equ SPF_ASYNC
        SVSFPurgeBeforeSpeak equ SPF_PURGEBEFORESPEAK
        SVSFIsFilename equ SPF_IS_FILENAME
        SVSFIsXML equ SPF_IS_XML
        SVSFIsNotXML equ SPF_IS_NOT_XML
        SVSFPersistXML equ SPF_PERSIST_XML
        SVSFNLPSpeakPunc equ SPF_NLP_SPEAK_PUNC
        SVSFParseSapi equ SPF_PARSE_SAPI
        SVSFParseSsml equ SPF_PARSE_SSML
        SVSFParseAutodetect equ SPF_PARSE_AUTODETECT
        SVSFNLPMask equ SPF_NLP_MASK
        SVSFParseMask equ SPF_PARSE_MASK
        SVSFVoiceMask equ SPF_VOICE_MASK
        SVSFUnusedFlags equ SPF_UNUSED_FLAGS

        SpeechVoiceEvents typedef SDWORD
        SVEStartInputStream equ (1 shl 1)
        SVEEndInputStream equ (1 shl 2)
        SVEVoiceChange equ (1 shl 3)
        SVEBookmark equ (1 shl 4)
        SVEWordBoundary equ (1 shl 5)
        SVEPhoneme equ (1 shl 6)
        SVESentenceBoundary equ (1 shl 7)
        SVEViseme equ (1 shl 8)
        SVEAudioLevel equ (1 shl 9)
        SVEPrivate equ (1 shl 15)
        SVEAllEvents equ 83feh

        DISPID_SpeechVoiceStatus typedef SDWORD
        DISPID_SVSCurrentStreamNumber equ 1
        DISPID_SVSLastStreamNumberQueued equ (DISPID_SVSCurrentStreamNumber + 1)
        DISPID_SVSLastResult equ (DISPID_SVSLastStreamNumberQueued + 1)
        DISPID_SVSRunningState equ (DISPID_SVSLastResult + 1)
        DISPID_SVSInputWordPosition equ (DISPID_SVSRunningState + 1)
        DISPID_SVSInputWordLength equ (DISPID_SVSInputWordPosition + 1)
        DISPID_SVSInputSentencePosition equ (DISPID_SVSInputWordLength + 1)
        DISPID_SVSInputSentenceLength equ (DISPID_SVSInputSentencePosition + 1)
        DISPID_SVSLastBookmark equ (DISPID_SVSInputSentenceLength + 1)
        DISPID_SVSLastBookmarkId equ (DISPID_SVSLastBookmark + 1)
        DISPID_SVSPhonemeId equ (DISPID_SVSLastBookmarkId + 1)
        DISPID_SVSVisemeId equ (DISPID_SVSPhonemeId + 1)

        SpeechRunState typedef SDWORD
        SRSEDone equ SPRS_DONE
        SRSEIsSpeaking equ SPRS_IS_SPEAKING

        SpeechVisemeType typedef SDWORD
        SVP_0 equ 0
        SVP_1 equ (SVP_0 + 1)
        SVP_2 equ (SVP_1 + 1)
        SVP_3 equ (SVP_2 + 1)
        SVP_4 equ (SVP_3 + 1)
        SVP_5 equ (SVP_4 + 1)
        SVP_6 equ (SVP_5 + 1)
        SVP_7 equ (SVP_6 + 1)
        SVP_8 equ (SVP_7 + 1)
        SVP_9 equ (SVP_8 + 1)
        SVP_10 equ (SVP_9 + 1)
        SVP_11 equ (SVP_10 + 1)
        SVP_12 equ (SVP_11 + 1)
        SVP_13 equ (SVP_12 + 1)
        SVP_14 equ (SVP_13 + 1)
        SVP_15 equ (SVP_14 + 1)
        SVP_16 equ (SVP_15 + 1)
        SVP_17 equ (SVP_16 + 1)
        SVP_18 equ (SVP_17 + 1)
        SVP_19 equ (SVP_18 + 1)
        SVP_20 equ (SVP_19 + 1)
        SVP_21 equ (SVP_20 + 1)

        SpeechVisemeFeature typedef SDWORD
        SVF_None equ 0
        SVF_Stressed equ SPVFEATURE_STRESSED
        SVF_Emphasis equ SPVFEATURE_EMPHASIS

        DISPID_SpeechVoiceEvent typedef SDWORD
        DISPID_SVEStreamStart equ 1
        DISPID_SVEStreamEnd equ (DISPID_SVEStreamStart + 1)
        DISPID_SVEVoiceChange equ (DISPID_SVEStreamEnd + 1)
        DISPID_SVEBookmark equ (DISPID_SVEVoiceChange + 1)
        DISPID_SVEWord equ (DISPID_SVEBookmark + 1)
        DISPID_SVEPhoneme equ (DISPID_SVEWord + 1)
        DISPID_SVESentenceBoundary equ (DISPID_SVEPhoneme + 1)
        DISPID_SVEViseme equ (DISPID_SVESentenceBoundary + 1)
        DISPID_SVEAudioLevel equ (DISPID_SVEViseme + 1)
        DISPID_SVEEnginePrivate equ (DISPID_SVEAudioLevel + 1)

        DISPID_SpeechRecognizer typedef SDWORD
        DISPID_SRRecognizer equ 1
        DISPID_SRAllowAudioInputFormatChangesOnNextSet equ (DISPID_SRRecognizer + 1)
        DISPID_SRAudioInput equ (DISPID_SRAllowAudioInputFormatChangesOnNextSet + 1)
        DISPID_SRAudioInputStream equ (DISPID_SRAudioInput + 1)
        DISPID_SRIsShared equ (DISPID_SRAudioInputStream + 1)
        DISPID_SRState equ (DISPID_SRIsShared + 1)
        DISPID_SRStatus equ (DISPID_SRState + 1)
        DISPID_SRProfile equ (DISPID_SRStatus + 1)
        DISPID_SREmulateRecognition equ (DISPID_SRProfile + 1)
        DISPID_SRCreateRecoContext equ (DISPID_SREmulateRecognition + 1)
        DISPID_SRGetFormat equ (DISPID_SRCreateRecoContext + 1)
        DISPID_SRSetPropertyNumber equ (DISPID_SRGetFormat + 1)
        DISPID_SRGetPropertyNumber equ (DISPID_SRSetPropertyNumber + 1)
        DISPID_SRSetPropertyString equ (DISPID_SRGetPropertyNumber + 1)
        DISPID_SRGetPropertyString equ (DISPID_SRSetPropertyString + 1)
        DISPID_SRIsUISupported equ (DISPID_SRGetPropertyString + 1)
        DISPID_SRDisplayUI equ (DISPID_SRIsUISupported + 1)
        DISPID_SRGetRecognizers equ (DISPID_SRDisplayUI + 1)
        DISPID_SVGetAudioInputs equ (DISPID_SRGetRecognizers + 1)
        DISPID_SVGetProfiles equ (DISPID_SVGetAudioInputs + 1)

        SpeechRecognizerState typedef SDWORD
        SRSInactive equ SPRST_INACTIVE
        SRSActive equ SPRST_ACTIVE
        SRSActiveAlways equ SPRST_ACTIVE_ALWAYS
        SRSInactiveWithPurge equ SPRST_INACTIVE_WITH_PURGE

        SpeechDisplayAttributes typedef SDWORD
        SDA_No_Trailing_Space equ 0
        SDA_One_Trailing_Space equ SPAF_ONE_TRAILING_SPACE
        SDA_Two_Trailing_Spaces equ SPAF_TWO_TRAILING_SPACES
        SDA_Consume_Leading_Spaces equ SPAF_CONSUME_LEADING_SPACES

        SpeechFormatType typedef SDWORD
        SFTInput equ SPWF_INPUT
        SFTSREngine equ SPWF_SRENGINE

        SpeechEmulationCompareFlags typedef SDWORD
        SECFIgnoreCase equ 1h
        SECFIgnoreKanaType equ 10000h
        SECFIgnoreWidth equ 20000h
        SECFNoSpecialChars equ 20000000h
        SECFEmulateResult equ 40000000h
        SECFDefault equ ((SECFIgnoreCase or SECFIgnoreKanaType) or SECFIgnoreWidth)

        DISPID_SpeechRecognizerStatus typedef SDWORD
        DISPID_SRSAudioStatus equ 1
        DISPID_SRSCurrentStreamPosition equ (DISPID_SRSAudioStatus + 1)
        DISPID_SRSCurrentStreamNumber equ (DISPID_SRSCurrentStreamPosition + 1)
        DISPID_SRSNumberOfActiveRules equ (DISPID_SRSCurrentStreamNumber + 1)
        DISPID_SRSClsidEngine equ (DISPID_SRSNumberOfActiveRules + 1)
        DISPID_SRSSupportedLanguages equ (DISPID_SRSClsidEngine + 1)

        DISPID_SpeechRecoContext typedef SDWORD
        DISPID_SRCRecognizer equ 1
        DISPID_SRCAudioInInterferenceStatus equ (DISPID_SRCRecognizer + 1)
        DISPID_SRCRequestedUIType equ (DISPID_SRCAudioInInterferenceStatus + 1)
        DISPID_SRCVoice equ (DISPID_SRCRequestedUIType + 1)
        DISPID_SRAllowVoiceFormatMatchingOnNextSet equ (DISPID_SRCVoice + 1)
        DISPID_SRCVoicePurgeEvent equ (DISPID_SRAllowVoiceFormatMatchingOnNextSet + 1)
        DISPID_SRCEventInterests equ (DISPID_SRCVoicePurgeEvent + 1)
        DISPID_SRCCmdMaxAlternates equ (DISPID_SRCEventInterests + 1)
        DISPID_SRCState equ (DISPID_SRCCmdMaxAlternates + 1)
        DISPID_SRCRetainedAudio equ (DISPID_SRCState + 1)
        DISPID_SRCRetainedAudioFormat equ (DISPID_SRCRetainedAudio + 1)
        DISPID_SRCPause equ (DISPID_SRCRetainedAudioFormat + 1)
        DISPID_SRCResume equ (DISPID_SRCPause + 1)
        DISPID_SRCCreateGrammar equ (DISPID_SRCResume + 1)
        DISPID_SRCCreateResultFromMemory equ (DISPID_SRCCreateGrammar + 1)
        DISPID_SRCBookmark equ (DISPID_SRCCreateResultFromMemory + 1)
        DISPID_SRCSetAdaptationData equ (DISPID_SRCBookmark + 1)

        SpeechRetainedAudioOptions typedef SDWORD
        SRAONone equ SPAO_NONE
        SRAORetainAudio equ SPAO_RETAIN_AUDIO

        SpeechBookmarkOptions typedef SDWORD
        SBONone equ SPBO_NONE
        SBOPause equ SPBO_PAUSE

        SpeechInterference typedef SDWORD
        SINone equ SPINTERFERENCE_NONE
        SINoise equ SPINTERFERENCE_NOISE
        SINoSignal equ SPINTERFERENCE_NOSIGNAL
        SITooLoud equ SPINTERFERENCE_TOOLOUD
        SITooQuiet equ SPINTERFERENCE_TOOQUIET
        SITooFast equ SPINTERFERENCE_TOOFAST
        SITooSlow equ SPINTERFERENCE_TOOSLOW

        SpeechRecoEvents typedef SDWORD
        SREStreamEnd equ (1 shl 0)
        SRESoundStart equ (1 shl 1)
        SRESoundEnd equ (1 shl 2)
        SREPhraseStart equ (1 shl 3)
        SRERecognition equ (1 shl 4)
        SREHypothesis equ (1 shl 5)
        SREBookmark equ (1 shl 6)
        SREPropertyNumChange equ (1 shl 7)
        SREPropertyStringChange equ (1 shl 8)
        SREFalseRecognition equ (1 shl 9)
        SREInterference equ (1 shl 10)
        SRERequestUI equ (1 shl 11)
        SREStateChange equ (1 shl 12)
        SREAdaptation equ (1 shl 13)
        SREStreamStart equ (1 shl 14)
        SRERecoOtherContext equ (1 shl 15)
        SREAudioLevel equ (1 shl 16)
        SREPrivate equ (1 shl 18)
        SREAllEvents equ 5ffffh

        SpeechRecoContextState typedef SDWORD
        SRCS_Disabled equ SPCS_DISABLED
        SRCS_Enabled equ SPCS_ENABLED

        DISPIDSPRG typedef SDWORD
        DISPID_SRGId equ 1
        DISPID_SRGRecoContext equ (DISPID_SRGId + 1)
        DISPID_SRGState equ (DISPID_SRGRecoContext + 1)
        DISPID_SRGRules equ (DISPID_SRGState + 1)
        DISPID_SRGReset equ (DISPID_SRGRules + 1)
        DISPID_SRGCommit equ (DISPID_SRGReset + 1)
        DISPID_SRGCmdLoadFromFile equ (DISPID_SRGCommit + 1)
        DISPID_SRGCmdLoadFromObject equ (DISPID_SRGCmdLoadFromFile + 1)
        DISPID_SRGCmdLoadFromResource equ (DISPID_SRGCmdLoadFromObject + 1)
        DISPID_SRGCmdLoadFromMemory equ (DISPID_SRGCmdLoadFromResource + 1)
        DISPID_SRGCmdLoadFromProprietaryGrammar equ (DISPID_SRGCmdLoadFromMemory + 1)
        DISPID_SRGCmdSetRuleState equ (DISPID_SRGCmdLoadFromProprietaryGrammar + 1)
        DISPID_SRGCmdSetRuleIdState equ (DISPID_SRGCmdSetRuleState + 1)
        DISPID_SRGDictationLoad equ (DISPID_SRGCmdSetRuleIdState + 1)
        DISPID_SRGDictationUnload equ (DISPID_SRGDictationLoad + 1)
        DISPID_SRGDictationSetState equ (DISPID_SRGDictationUnload + 1)
        DISPID_SRGSetWordSequenceData equ (DISPID_SRGDictationSetState + 1)
        DISPID_SRGSetTextSelection equ (DISPID_SRGSetWordSequenceData + 1)
        DISPID_SRGIsPronounceable equ (DISPID_SRGSetTextSelection + 1)

        SpeechLoadOption typedef SDWORD
        SLOStatic equ SPLO_STATIC
        SLODynamic equ SPLO_DYNAMIC

        SpeechWordPronounceable typedef SDWORD
        SWPUnknownWordUnpronounceable equ SPWP_UNKNOWN_WORD_UNPRONOUNCEABLE
        SWPUnknownWordPronounceable equ SPWP_UNKNOWN_WORD_PRONOUNCEABLE
        SWPKnownWordPronounceable equ SPWP_KNOWN_WORD_PRONOUNCEABLE

        SpeechGrammarState typedef SDWORD
        SGSEnabled equ SPGS_ENABLED
        SGSDisabled equ SPGS_DISABLED
        SGSExclusive equ SPGS_EXCLUSIVE

        SpeechRuleState typedef SDWORD
        SGDSInactive equ SPRS_INACTIVE
        SGDSActive equ SPRS_ACTIVE
        SGDSActiveWithAutoPause equ SPRS_ACTIVE_WITH_AUTO_PAUSE
        SGDSActiveUserDelimited equ SPRS_ACTIVE_USER_DELIMITED

        SpeechRuleAttributes typedef SDWORD
        SRATopLevel equ SPRAF_TopLevel
        SRADefaultToActive equ SPRAF_Active
        SRAExport equ SPRAF_Export
        SRAImport equ SPRAF_Import
        SRAInterpreter equ SPRAF_Interpreter
        SRADynamic equ SPRAF_Dynamic
        SRARoot equ SPRAF_Root

        SpeechGrammarWordType typedef SDWORD
        SGDisplay equ SPWT_DISPLAY
        SGLexical equ SPWT_LEXICAL
        SGPronounciation equ SPWT_PRONUNCIATION
        SGLexicalNoSpecialChars equ SPWT_LEXICAL_NO_SPECIAL_CHARS

        DISPID_SpeechRecoContextEvents typedef SDWORD
        DISPID_SRCEStartStream equ 1
        DISPID_SRCEEndStream equ (DISPID_SRCEStartStream + 1)
        DISPID_SRCEBookmark equ (DISPID_SRCEEndStream + 1)
        DISPID_SRCESoundStart equ (DISPID_SRCEBookmark + 1)
        DISPID_SRCESoundEnd equ (DISPID_SRCESoundStart + 1)
        DISPID_SRCEPhraseStart equ (DISPID_SRCESoundEnd + 1)
        DISPID_SRCERecognition equ (DISPID_SRCEPhraseStart + 1)
        DISPID_SRCEHypothesis equ (DISPID_SRCERecognition + 1)
        DISPID_SRCEPropertyNumberChange equ (DISPID_SRCEHypothesis + 1)
        DISPID_SRCEPropertyStringChange equ (DISPID_SRCEPropertyNumberChange + 1)
        DISPID_SRCEFalseRecognition equ (DISPID_SRCEPropertyStringChange + 1)
        DISPID_SRCEInterference equ (DISPID_SRCEFalseRecognition + 1)
        DISPID_SRCERequestUI equ (DISPID_SRCEInterference + 1)
        DISPID_SRCERecognizerStateChange equ (DISPID_SRCERequestUI + 1)
        DISPID_SRCEAdaptation equ (DISPID_SRCERecognizerStateChange + 1)
        DISPID_SRCERecognitionForOtherContext equ (DISPID_SRCEAdaptation + 1)
        DISPID_SRCEAudioLevel equ (DISPID_SRCERecognitionForOtherContext + 1)
        DISPID_SRCEEnginePrivate equ (DISPID_SRCEAudioLevel + 1)

        SpeechRecognitionType typedef SDWORD
        SRTStandard equ 0
        SRTAutopause equ SPREF_AutoPause
        SRTEmulated equ SPREF_Emulated
        SRTSMLTimeout equ SPREF_SMLTimeout
        SRTExtendableParse equ SPREF_ExtendableParse
        SRTReSent equ SPREF_ReSent

        DISPID_SpeechGrammarRule typedef SDWORD
        DISPID_SGRAttributes equ 1
        DISPID_SGRInitialState equ (DISPID_SGRAttributes + 1)
        DISPID_SGRName equ (DISPID_SGRInitialState + 1)
        DISPID_SGRId equ (DISPID_SGRName + 1)
        DISPID_SGRClear equ (DISPID_SGRId + 1)
        DISPID_SGRAddResource equ (DISPID_SGRClear + 1)
        DISPID_SGRAddState equ (DISPID_SGRAddResource + 1)

        DISPID_SpeechGrammarRules typedef SDWORD
        DISPID_SGRsCount equ 1
        DISPID_SGRsDynamic equ (DISPID_SGRsCount + 1)
        DISPID_SGRsAdd equ (DISPID_SGRsDynamic + 1)
        DISPID_SGRsCommit equ (DISPID_SGRsAdd + 1)
        DISPID_SGRsCommitAndSave equ (DISPID_SGRsCommit + 1)
        DISPID_SGRsFindRule equ (DISPID_SGRsCommitAndSave + 1)
        DISPID_SGRsItem equ DISPID_VALUE
        DISPID_SGRs_NewEnum equ DISPID_NEWENUM

        DISPID_SpeechGrammarRuleState typedef SDWORD
        DISPID_SGRSRule equ 1
        DISPID_SGRSTransitions equ (DISPID_SGRSRule + 1)
        DISPID_SGRSAddWordTransition equ (DISPID_SGRSTransitions + 1)
        DISPID_SGRSAddRuleTransition equ (DISPID_SGRSAddWordTransition + 1)
        DISPID_SGRSAddSpecialTransition equ (DISPID_SGRSAddRuleTransition + 1)

        SpeechSpecialTransitionType typedef SDWORD
        SSTTWildcard equ 1
        SSTTDictation equ (SSTTWildcard + 1)
        SSTTTextBuffer equ (SSTTDictation + 1)

        DISPID_SpeechGrammarRuleStateTransitions typedef SDWORD
        DISPID_SGRSTsCount equ 1
        DISPID_SGRSTsItem equ DISPID_VALUE
        DISPID_SGRSTs_NewEnum equ DISPID_NEWENUM

        DISPID_SpeechGrammarRuleStateTransition typedef SDWORD
        DISPID_SGRSTType equ 1
        DISPID_SGRSTText equ (DISPID_SGRSTType + 1)
        DISPID_SGRSTRule equ (DISPID_SGRSTText + 1)
        DISPID_SGRSTWeight equ (DISPID_SGRSTRule + 1)
        DISPID_SGRSTPropertyName equ (DISPID_SGRSTWeight + 1)
        DISPID_SGRSTPropertyId equ (DISPID_SGRSTPropertyName + 1)
        DISPID_SGRSTPropertyValue equ (DISPID_SGRSTPropertyId + 1)
        DISPID_SGRSTNextState equ (DISPID_SGRSTPropertyValue + 1)

        SpeechGrammarRuleStateTransitionType typedef SDWORD
        SGRSTTEpsilon equ 0
        SGRSTTWord equ (SGRSTTEpsilon + 1)
        SGRSTTRule equ (SGRSTTWord + 1)
        SGRSTTDictation equ (SGRSTTRule + 1)
        SGRSTTWildcard equ (SGRSTTDictation + 1)
        SGRSTTTextBuffer equ (SGRSTTWildcard + 1)

        DISPIDSPTSI typedef SDWORD
        DISPIDSPTSI_ActiveOffset equ 1
        DISPIDSPTSI_ActiveLength equ (DISPIDSPTSI_ActiveOffset + 1)
        DISPIDSPTSI_SelectionOffset equ (DISPIDSPTSI_ActiveLength + 1)
        DISPIDSPTSI_SelectionLength equ (DISPIDSPTSI_SelectionOffset + 1)

        DISPID_SpeechRecoResult typedef SDWORD
        DISPID_SRRRecoContext equ 1
        DISPID_SRRTimes equ (DISPID_SRRRecoContext + 1)
        DISPID_SRRAudioFormat equ (DISPID_SRRTimes + 1)
        DISPID_SRRPhraseInfo equ (DISPID_SRRAudioFormat + 1)
        DISPID_SRRAlternates equ (DISPID_SRRPhraseInfo + 1)
        DISPID_SRRAudio equ (DISPID_SRRAlternates + 1)
        DISPID_SRRSpeakAudio equ (DISPID_SRRAudio + 1)
        DISPID_SRRSaveToMemory equ (DISPID_SRRSpeakAudio + 1)
        DISPID_SRRDiscardResultInfo equ (DISPID_SRRSaveToMemory + 1)

        SpeechDiscardType typedef SDWORD
        SDTProperty equ SPDF_PROPERTY
        SDTReplacement equ SPDF_REPLACEMENT
        SDTRule equ SPDF_RULE
        SDTDisplayText equ SPDF_DISPLAYTEXT
        SDTLexicalForm equ SPDF_LEXICALFORM
        SDTPronunciation equ SPDF_PRONUNCIATION
        SDTAudio equ SPDF_AUDIO
        SDTAlternates equ SPDF_ALTERNATES
        SDTAll equ SPDF_ALL

        DISPID_SpeechXMLRecoResult typedef SDWORD
        DISPID_SRRGetXMLResult equ (DISPID_SRRDiscardResultInfo + 1)
        DISPID_SRRGetXMLErrorInfo equ (DISPID_SRRGetXMLResult + 1)

        DISPID_SpeechRecoResult2 typedef SDWORD
        DISPID_SRRSetTextFeedback equ (DISPID_SRRGetXMLErrorInfo + 1)

        DISPID_SpeechPhraseBuilder typedef SDWORD
        DISPID_SPPBRestorePhraseFromMemory equ 1

        DISPID_SpeechRecoResultTimes typedef SDWORD
        DISPID_SRRTStreamTime equ 1
        DISPID_SRRTLength equ (DISPID_SRRTStreamTime + 1)
        DISPID_SRRTTickCount equ (DISPID_SRRTLength + 1)
        DISPID_SRRTOffsetFromStart equ (DISPID_SRRTTickCount + 1)

        DISPID_SpeechPhraseAlternate typedef SDWORD
        DISPID_SPARecoResult equ 1
        DISPID_SPAStartElementInResult equ (DISPID_SPARecoResult + 1)
        DISPID_SPANumberOfElementsInResult equ (DISPID_SPAStartElementInResult + 1)
        DISPID_SPAPhraseInfo equ (DISPID_SPANumberOfElementsInResult + 1)
        DISPID_SPACommit equ (DISPID_SPAPhraseInfo + 1)

        DISPID_SpeechPhraseAlternates typedef SDWORD
        DISPID_SPAsCount equ 1
        DISPID_SPAsItem equ DISPID_VALUE
        DISPID_SPAs_NewEnum equ DISPID_NEWENUM

        DISPID_SpeechPhraseInfo typedef SDWORD
        DISPID_SPILanguageId equ 1
        DISPID_SPIGrammarId equ (DISPID_SPILanguageId + 1)
        DISPID_SPIStartTime equ (DISPID_SPIGrammarId + 1)
        DISPID_SPIAudioStreamPosition equ (DISPID_SPIStartTime + 1)
        DISPID_SPIAudioSizeBytes equ (DISPID_SPIAudioStreamPosition + 1)
        DISPID_SPIRetainedSizeBytes equ (DISPID_SPIAudioSizeBytes + 1)
        DISPID_SPIAudioSizeTime equ (DISPID_SPIRetainedSizeBytes + 1)
        DISPID_SPIRule equ (DISPID_SPIAudioSizeTime + 1)
        DISPID_SPIProperties equ (DISPID_SPIRule + 1)
        DISPID_SPIElements equ (DISPID_SPIProperties + 1)
        DISPID_SPIReplacements equ (DISPID_SPIElements + 1)
        DISPID_SPIEngineId equ (DISPID_SPIReplacements + 1)
        DISPID_SPIEnginePrivateData equ (DISPID_SPIEngineId + 1)
        DISPID_SPISaveToMemory equ (DISPID_SPIEnginePrivateData + 1)
        DISPID_SPIGetText equ (DISPID_SPISaveToMemory + 1)
        DISPID_SPIGetDisplayAttributes equ (DISPID_SPIGetText + 1)

        DISPID_SpeechPhraseElement typedef SDWORD
        DISPID_SPEAudioTimeOffset equ 1
        DISPID_SPEAudioSizeTime equ (DISPID_SPEAudioTimeOffset + 1)
        DISPID_SPEAudioStreamOffset equ (DISPID_SPEAudioSizeTime + 1)
        DISPID_SPEAudioSizeBytes equ (DISPID_SPEAudioStreamOffset + 1)
        DISPID_SPERetainedStreamOffset equ (DISPID_SPEAudioSizeBytes + 1)
        DISPID_SPERetainedSizeBytes equ (DISPID_SPERetainedStreamOffset + 1)
        DISPID_SPEDisplayText equ (DISPID_SPERetainedSizeBytes + 1)
        DISPID_SPELexicalForm equ (DISPID_SPEDisplayText + 1)
        DISPID_SPEPronunciation equ (DISPID_SPELexicalForm + 1)
        DISPID_SPEDisplayAttributes equ (DISPID_SPEPronunciation + 1)
        DISPID_SPERequiredConfidence equ (DISPID_SPEDisplayAttributes + 1)
        DISPID_SPEActualConfidence equ (DISPID_SPERequiredConfidence + 1)
        DISPID_SPEEngineConfidence equ (DISPID_SPEActualConfidence + 1)

        SpeechEngineConfidence typedef SDWORD
        SECLowConfidence equ -1
        SECNormalConfidence equ 0
        SECHighConfidence equ 1

        DISPID_SpeechPhraseElements typedef SDWORD
        DISPID_SPEsCount equ 1
        DISPID_SPEsItem equ DISPID_VALUE
        DISPID_SPEs_NewEnum equ DISPID_NEWENUM

        DISPID_SpeechPhraseReplacement typedef SDWORD
        DISPID_SPRDisplayAttributes equ 1
        DISPID_SPRText equ (DISPID_SPRDisplayAttributes + 1)
        DISPID_SPRFirstElement equ (DISPID_SPRText + 1)
        DISPID_SPRNumberOfElements equ (DISPID_SPRFirstElement + 1)

        DISPID_SpeechPhraseReplacements typedef SDWORD
        DISPID_SPRsCount equ 1
        DISPID_SPRsItem equ DISPID_VALUE
        DISPID_SPRs_NewEnum equ DISPID_NEWENUM

        DISPID_SpeechPhraseProperty typedef SDWORD
        DISPID_SPPName equ 1
        DISPID_SPPId equ (DISPID_SPPName + 1)
        DISPID_SPPValue equ (DISPID_SPPId + 1)
        DISPID_SPPFirstElement equ (DISPID_SPPValue + 1)
        DISPID_SPPNumberOfElements equ (DISPID_SPPFirstElement + 1)
        DISPID_SPPEngineConfidence equ (DISPID_SPPNumberOfElements + 1)
        DISPID_SPPConfidence equ (DISPID_SPPEngineConfidence + 1)
        DISPID_SPPParent equ (DISPID_SPPConfidence + 1)
        DISPID_SPPChildren equ (DISPID_SPPParent + 1)

        DISPID_SpeechPhraseProperties typedef SDWORD
        DISPID_SPPsCount equ 1
        DISPID_SPPsItem equ DISPID_VALUE
        DISPID_SPPs_NewEnum equ DISPID_NEWENUM

        DISPID_SpeechPhraseRule typedef SDWORD
        DISPID_SPRuleName equ 1
        DISPID_SPRuleId equ (DISPID_SPRuleName + 1)
        DISPID_SPRuleFirstElement equ (DISPID_SPRuleId + 1)
        DISPID_SPRuleNumberOfElements equ (DISPID_SPRuleFirstElement + 1)
        DISPID_SPRuleParent equ (DISPID_SPRuleNumberOfElements + 1)
        DISPID_SPRuleChildren equ (DISPID_SPRuleParent + 1)
        DISPID_SPRuleConfidence equ (DISPID_SPRuleChildren + 1)
        DISPID_SPRuleEngineConfidence equ (DISPID_SPRuleConfidence + 1)

        DISPID_SpeechPhraseRules typedef SDWORD
        DISPID_SPRulesCount equ 1
        DISPID_SPRulesItem equ DISPID_VALUE
        DISPID_SPRules_NewEnum equ DISPID_NEWENUM

        DISPID_SpeechLexicon typedef SDWORD
        DISPID_SLGenerationId equ 1
        DISPID_SLGetWords equ (DISPID_SLGenerationId + 1)
        DISPID_SLAddPronunciation equ (DISPID_SLGetWords + 1)
        DISPID_SLAddPronunciationByPhoneIds equ (DISPID_SLAddPronunciation + 1)
        DISPID_SLRemovePronunciation equ (DISPID_SLAddPronunciationByPhoneIds + 1)
        DISPID_SLRemovePronunciationByPhoneIds equ (DISPID_SLRemovePronunciation + 1)
        DISPID_SLGetPronunciations equ (DISPID_SLRemovePronunciationByPhoneIds + 1)
        DISPID_SLGetGenerationChange equ (DISPID_SLGetPronunciations + 1)

        SpeechLexiconType typedef SDWORD
        SLTUser equ eLEXTYPE_USER
        SLTApp equ eLEXTYPE_APP

        SpeechPartOfSpeech typedef SDWORD
        SPSNotOverriden equ SPPS_NotOverriden
        SPSUnknown equ SPPS_Unknown
        SPSNoun equ SPPS_Noun
        SPSVerb equ SPPS_Verb
        SPSModifier equ SPPS_Modifier
        SPSFunction equ SPPS_Function
        SPSInterjection equ SPPS_Interjection
        SPSLMA equ SPPS_LMA
        SPSSuppressWord equ SPPS_SuppressWord

        DISPID_SpeechLexiconWords typedef SDWORD
        DISPID_SLWsCount equ 1
        DISPID_SLWsItem equ DISPID_VALUE
        DISPID_SLWs_NewEnum equ DISPID_NEWENUM

        SpeechWordType typedef SDWORD
        SWTAdded equ eWORDTYPE_ADDED
        SWTDeleted equ eWORDTYPE_DELETED

        DISPID_SpeechLexiconWord typedef SDWORD
        DISPID_SLWLangId equ 1
        DISPID_SLWType equ (DISPID_SLWLangId + 1)
        DISPID_SLWWord equ (DISPID_SLWType + 1)
        DISPID_SLWPronunciations equ (DISPID_SLWWord + 1)

        DISPID_SpeechLexiconProns typedef SDWORD
        DISPID_SLPsCount equ 1
        DISPID_SLPsItem equ DISPID_VALUE
        DISPID_SLPs_NewEnum equ DISPID_NEWENUM

        DISPID_SpeechLexiconPronunciation typedef SDWORD
        DISPID_SLPType equ 1
        DISPID_SLPLangId equ (DISPID_SLPType + 1)
        DISPID_SLPPartOfSpeech equ (DISPID_SLPLangId + 1)
        DISPID_SLPPhoneIds equ (DISPID_SLPPartOfSpeech + 1)
        DISPID_SLPSymbolic equ (DISPID_SLPPhoneIds + 1)

        DISPID_SpeechPhoneConverter typedef SDWORD
        DISPID_SPCLangId equ 1
        DISPID_SPCPhoneToId equ (DISPID_SPCLangId + 1)
        DISPID_SPCIdToPhone equ (DISPID_SPCPhoneToId + 1)

      endif
      externdef LIBID_SpeechLib:IID
      ifndef __ISpeechDataKey_INTERFACE_DEFINED__
        ifndef __ISpeechDataKey_INTERFACE_DEFINED__
        __ISpeechDataKey_INTERFACE_DEFINED__ equ <>
        endif
        externdef IID_ISpeechDataKey:IID
        ;[...]
        COM_INTERFACE_BEG ISpeechDataKey, IDispatch, <CE17C09B-4EFA-44d5-A4C9-59D9585AB0CD>
          COM_MTD_STD SetBinaryValue, BSTR, VARIANT
          COM_MTD_STD GetBinaryValue, BSTR, ptr VARIANT
          COM_MTD_STD SetStringValue, BSTR, BSTR
          COM_MTD_STD GetStringValue, BSTR, ptr BSTR
          COM_MTD_STD SetLongValue, BSTR, SDWORD
          COM_MTD_STD GetLongValue, BSTR, ptr SDWORD
          COM_MTD_STD OpenKey, BSTR, ptr ptr ISpeechDataKey
          COM_MTD_STD CreateKey, BSTR, ptr ptr ISpeechDataKey
          COM_MTD_STD DeleteKey, BSTR
          COM_MTD_STD DeleteValue, BSTR
          COM_MTD_STD EnumKeys, SDWORD, ptr BSTR
          COM_MTD_STD EnumValues, SDWORD, ptr BSTR
        COM_INTERFACE_END
      endif
      ifndef __ISpeechObjectToken_INTERFACE_DEFINED__
        ifndef __ISpeechObjectToken_INTERFACE_DEFINED__
        __ISpeechObjectToken_INTERFACE_DEFINED__ equ <>
        endif
        externdef IID_ISpeechObjectToken:IID
        ;[...]
        COM_INTERFACE_BEG ISpeechObjectToken, IDispatch, <C74A3ADC-B727-4500-A84A-B526721C8B8C>
          COM_MTD_STD get_Id, ptr BSTR
          COM_MTD_STD get_DataKey, ptr ptr ISpeechDataKey
          COM_MTD_STD get_Category, ptr ptr ISpeechObjectTokenCategory
          COM_MTD_STD GetDescription, SDWORD, ptr BSTR
          COM_MTD_STD SetId, BSTR, BSTR, VARIANT_BOOL
          COM_MTD_STD GetAttribute, BSTR, ptr BSTR
          COM_MTD_STD CreateInstance, ptr IUnknown, SpeechTokenContext, ptr ptr IUnknown
          COM_MTD_STD Remove, BSTR
          COM_MTD_STD GetStorageFileName, BSTR, BSTR, BSTR, SpeechTokenShellFolder, ptr BSTR
          COM_MTD_STD RemoveStorageFileName, BSTR, BSTR, VARIANT_BOOL
          COM_MTD_STD IsUISupported, BSTR, ptr VARIANT, ptr IUnknown, ptr VARIANT_BOOL
          COM_MTD_STD DisplayUI, SDWORD, BSTR, BSTR, ptr VARIANT, ptr IUnknown
          COM_MTD_STD MatchesAttributes, BSTR, ptr VARIANT_BOOL
        COM_INTERFACE_END
      endif
      ifndef __ISpeechObjectTokens_INTERFACE_DEFINED__
        ifndef __ISpeechObjectTokens_INTERFACE_DEFINED__
        __ISpeechObjectTokens_INTERFACE_DEFINED__ equ <>
        endif
        externdef IID_ISpeechObjectTokens:IID
        ;[...]
        COM_INTERFACE_BEG ISpeechObjectTokens, IDispatch, <9285B776-2E7B-4bc0-B53E-580EB6FA967F>
          COM_MTD_STD get_Count, ptr SDWORD
          COM_MTD_STD Item, SDWORD, ptr ptr ISpeechObjectToken
          COM_MTD_STD get__NewEnum, ptr ptr IUnknown
        COM_INTERFACE_END
      endif
      ifndef __ISpeechObjectTokenCategory_INTERFACE_DEFINED__
        ifndef __ISpeechObjectTokenCategory_INTERFACE_DEFINED__
        __ISpeechObjectTokenCategory_INTERFACE_DEFINED__ equ <>
        endif
        externdef IID_ISpeechObjectTokenCategory:IID
        ;[...]
        COM_INTERFACE_BEG ISpeechObjectTokenCategory, IDispatch, <CA7EAC50-2D01-4145-86D4-5AE7D70F4469>
          COM_MTD_STD get_Id, ptr BSTR
          COM_MTD_STD put_Default, BSTR
          COM_MTD_STD get_Default, ptr BSTR
          COM_MTD_STD SetId, BSTR, VARIANT_BOOL
          COM_MTD_STD GetDataKey, SpeechDataKeyLocation, ptr ptr ISpeechDataKey
          COM_MTD_STD EnumerateTokens, BSTR, BSTR, ptr ptr ISpeechObjectTokens
        COM_INTERFACE_END
      endif
      ifndef __ISpeechAudioBufferInfo_INTERFACE_DEFINED__
        ifndef __ISpeechAudioBufferInfo_INTERFACE_DEFINED__
        __ISpeechAudioBufferInfo_INTERFACE_DEFINED__ equ <>
        endif
        externdef IID_ISpeechAudioBufferInfo:IID
        ;[...]
        COM_INTERFACE_BEG ISpeechAudioBufferInfo, IDispatch, <11B103D8-1142-4edf-A093-82FB3915F8CC>
          COM_MTD_STD get_MinNotification, ptr SDWORD
          COM_MTD_STD put_MinNotification, SDWORD
          COM_MTD_STD get_BufferSize, ptr SDWORD
          COM_MTD_STD put_BufferSize, SDWORD
          COM_MTD_STD get_EventBias, ptr SDWORD
          COM_MTD_STD put_EventBias, SDWORD
        COM_INTERFACE_END
      endif
      ifndef __ISpeechAudioStatus_INTERFACE_DEFINED__
        ifndef __ISpeechAudioStatus_INTERFACE_DEFINED__
        __ISpeechAudioStatus_INTERFACE_DEFINED__ equ <>
        endif
        externdef IID_ISpeechAudioStatus:IID
        ;[...]
        COM_INTERFACE_BEG ISpeechAudioStatus, IDispatch, <C62D9C91-7458-47f6-862D-1EF86FB0B278>
          COM_MTD_STD get_FreeBufferSpace, ptr SDWORD
          COM_MTD_STD get_NonBlockingIO, ptr SDWORD
          COM_MTD_STD get_State, ptr SpeechAudioState
          COM_MTD_STD get_CurrentSeekPosition, ptr VARIANT
          COM_MTD_STD get_CurrentDevicePosition, ptr VARIANT
        COM_INTERFACE_END
      endif
      ifndef __ISpeechAudioFormat_INTERFACE_DEFINED__
        ifndef __ISpeechAudioFormat_INTERFACE_DEFINED__
        __ISpeechAudioFormat_INTERFACE_DEFINED__ equ <>
        endif
        externdef IID_ISpeechAudioFormat:IID
        ;[...]
        COM_INTERFACE_BEG ISpeechAudioFormat, IDispatch, <E6E9C590-3E18-40e3-8299-061F98BDE7C7>
          COM_MTD_STD get_Type, ptr SpeechAudioFormatType
          COM_MTD_STD put_Type, SpeechAudioFormatType
          COM_MTD_STD get_Guid, ptr BSTR
          COM_MTD_STD put_Guid, BSTR
          COM_MTD_STD GetWaveFormatEx, ptr ptr ISpeechWaveFormatEx
          COM_MTD_STD SetWaveFormatEx, ptr ISpeechWaveFormatEx
        COM_INTERFACE_END
      endif
      ifndef __ISpeechWaveFormatEx_INTERFACE_DEFINED__
        ifndef __ISpeechWaveFormatEx_INTERFACE_DEFINED__
        __ISpeechWaveFormatEx_INTERFACE_DEFINED__ equ <>
        endif
        externdef IID_ISpeechWaveFormatEx:IID
        ;[...]
        COM_INTERFACE_BEG ISpeechWaveFormatEx, IDispatch, <7A1EF0D5-1581-4741-88E4-209A49F11A10>
          COM_MTD_STD get_FormatTag, ptr SWORD
          COM_MTD_STD put_FormatTag, SWORD
          COM_MTD_STD get_Channels, ptr SWORD
          COM_MTD_STD put_Channels, SWORD
          COM_MTD_STD get_SamplesPerSec, ptr SDWORD
          COM_MTD_STD put_SamplesPerSec, SDWORD
          COM_MTD_STD get_AvgBytesPerSec, ptr SDWORD
          COM_MTD_STD put_AvgBytesPerSec, SDWORD
          COM_MTD_STD get_BlockAlign, ptr SWORD
          COM_MTD_STD put_BlockAlign, SWORD
          COM_MTD_STD get_BitsPerSample, ptr SWORD
          COM_MTD_STD put_BitsPerSample, SWORD
          COM_MTD_STD get_ExtraData, ptr VARIANT
          COM_MTD_STD put_ExtraData, VARIANT
        COM_INTERFACE_END
      endif
      ifndef __ISpeechBaseStream_INTERFACE_DEFINED__
        ifndef __ISpeechBaseStream_INTERFACE_DEFINED__
        __ISpeechBaseStream_INTERFACE_DEFINED__ equ <>
        endif
        externdef IID_ISpeechBaseStream:IID
        ;[...]
        COM_INTERFACE_BEG ISpeechBaseStream, IDispatch, <6450336F-7D49-4ced-8097-49D6DEE37294>
          COM_MTD_STD get_Format, ptr ptr ISpeechAudioFormat
          COM_MTD_STD putref_Format, ptr ISpeechAudioFormat
          COM_MTD_STD Read, ptr VARIANT, SDWORD, ptr SDWORD
          COM_MTD_STD Write, VARIANT, ptr SDWORD
          COM_MTD_STD Seek, VARIANT, SpeechStreamSeekPositionType, ptr VARIANT
        COM_INTERFACE_END
      endif
      ifndef __ISpeechFileStream_INTERFACE_DEFINED__
        ifndef __ISpeechFileStream_INTERFACE_DEFINED__
        __ISpeechFileStream_INTERFACE_DEFINED__ equ <>
        endif
        externdef IID_ISpeechFileStream:IID
        ;[...]
        COM_INTERFACE_BEG ISpeechFileStream, ISpeechBaseStream, <AF67F125-AB39-4e93-B4A2-CC2E66E182A7>
          COM_MTD_STD Open, BSTR, SpeechStreamFileMode, VARIANT_BOOL
          COM_MTD_STD Close
        COM_INTERFACE_END
      endif
      ifndef __ISpeechMemoryStream_INTERFACE_DEFINED__
        ifndef __ISpeechMemoryStream_INTERFACE_DEFINED__
        __ISpeechMemoryStream_INTERFACE_DEFINED__ equ <>
        endif
        externdef IID_ISpeechMemoryStream:IID
        ;[...]
        COM_INTERFACE_BEG ISpeechMemoryStream, ISpeechBaseStream, <EEB14B68-808B-4abe-A5EA-B51DA7588008>
          COM_MTD_STD SetData, VARIANT
          COM_MTD_STD GetData, ptr VARIANT
        COM_INTERFACE_END
      endif
      ifndef __ISpeechCustomStream_INTERFACE_DEFINED__
        ifndef __ISpeechCustomStream_INTERFACE_DEFINED__
        __ISpeechCustomStream_INTERFACE_DEFINED__ equ <>
        endif
        externdef IID_ISpeechCustomStream:IID
        ;[...]
        COM_INTERFACE_BEG ISpeechCustomStream, ISpeechBaseStream, <1A9E9F4F-104F-4db8-A115-EFD7FD0C97AE>
          COM_MTD_STD get_BaseStream, ptr ptr IUnknown
          COM_MTD_STD putref_BaseStream, ptr IUnknown
        COM_INTERFACE_END
      endif
      ifndef __ISpeechAudio_INTERFACE_DEFINED__
        ifndef __ISpeechAudio_INTERFACE_DEFINED__
        __ISpeechAudio_INTERFACE_DEFINED__ equ <>
        endif
        externdef IID_ISpeechAudio:IID
        ;[...]
        COM_INTERFACE_BEG ISpeechAudio, ISpeechBaseStream, <CFF8E175-019E-11d3-A08E-00C04F8EF9B5>
          COM_MTD_STD get_Status, ptr ptr ISpeechAudioStatus
          COM_MTD_STD get_BufferInfo, ptr ptr ISpeechAudioBufferInfo
          COM_MTD_STD get_DefaultFormat, ptr ptr ISpeechAudioFormat
          COM_MTD_STD get_Volume, ptr SDWORD
          COM_MTD_STD put_Volume, SDWORD
          COM_MTD_STD get_BufferNotifySize, ptr SDWORD
          COM_MTD_STD put_BufferNotifySize, SDWORD
          COM_MTD_STD get_EventHandle, ptr SDWORD
          COM_MTD_STD SetState, SpeechAudioState
        COM_INTERFACE_END
      endif
      ifndef __ISpeechMMSysAudio_INTERFACE_DEFINED__
        ifndef __ISpeechMMSysAudio_INTERFACE_DEFINED__
        __ISpeechMMSysAudio_INTERFACE_DEFINED__ equ <>
        endif
        externdef IID_ISpeechMMSysAudio:IID
        ;[...]
        COM_INTERFACE_BEG ISpeechMMSysAudio, ISpeechAudio, <3C76AF6D-1FD7-4831-81D1-3B71D5A13C44>
          COM_MTD_STD get_DeviceId, ptr SDWORD
          COM_MTD_STD put_DeviceId, SDWORD
          COM_MTD_STD get_LineId, ptr SDWORD
          COM_MTD_STD put_LineId, SDWORD
          COM_MTD_STD get_MMHandle, ptr SDWORD
        COM_INTERFACE_END
      endif
      ifndef __ISpeechVoice_INTERFACE_DEFINED__
        ifndef __ISpeechVoice_INTERFACE_DEFINED__
        __ISpeechVoice_INTERFACE_DEFINED__ equ <>
        endif
        externdef IID_ISpeechVoice:IID
        ;[...]
        COM_INTERFACE_BEG ISpeechVoice, IDispatch, <269316D8-57BD-11D2-9EEE-00C04F797396>
          COM_MTD_STD get_Status, ptr ptr ISpeechVoiceStatus
          COM_MTD_STD get_Voice, ptr ptr ISpeechObjectToken
          COM_MTD_STD putref_Voice, ptr ISpeechObjectToken
          COM_MTD_STD get_AudioOutput, ptr ptr ISpeechObjectToken
          COM_MTD_STD putref_AudioOutput, ptr ISpeechObjectToken
          COM_MTD_STD get_AudioOutputStream, ptr ptr ISpeechBaseStream
          COM_MTD_STD putref_AudioOutputStream, ptr ISpeechBaseStream
          COM_MTD_STD get_Rate, ptr SDWORD
          COM_MTD_STD put_Rate, SDWORD
          COM_MTD_STD get_Volume, ptr SDWORD
          COM_MTD_STD put_Volume, SDWORD
          COM_MTD_STD put_AllowAudioOutputFormatChangesOnNextSet, VARIANT_BOOL
          COM_MTD_STD get_AllowAudioOutputFormatChangesOnNextSet, ptr VARIANT_BOOL
          COM_MTD_STD get_EventInterests, ptr SpeechVoiceEvents
          COM_MTD_STD put_EventInterests, SpeechVoiceEvents
          COM_MTD_STD put_Priority, SpeechVoicePriority
          COM_MTD_STD get_Priority, ptr SpeechVoicePriority
          COM_MTD_STD put_AlertBoundary, SpeechVoiceEvents
          COM_MTD_STD get_AlertBoundary, ptr SpeechVoiceEvents
          COM_MTD_STD put_SynchronousSpeakTimeout, SDWORD
          COM_MTD_STD get_SynchronousSpeakTimeout, ptr SDWORD
          COM_MTD_STD Speak, BSTR, SpeechVoiceSpeakFlags, ptr SDWORD
          COM_MTD_STD SpeakStream, ptr ISpeechBaseStream, SpeechVoiceSpeakFlags, ptr SDWORD
          COM_MTD_STD Pause
          COM_MTD_STD Resume
          COM_MTD_STD Skip, BSTR, SDWORD, ptr SDWORD
          COM_MTD_STD GetVoices, BSTR, BSTR, ptr ptr ISpeechObjectTokens
          COM_MTD_STD GetAudioOutputs, BSTR, BSTR, ptr ptr ISpeechObjectTokens
          COM_MTD_STD WaitUntilDone, SDWORD, ptr VARIANT_BOOL
          COM_MTD_STD SpeakCompleteEvent, ptr SDWORD
          COM_MTD_STD IsUISupported, BSTR, ptr VARIANT, ptr VARIANT_BOOL
          COM_MTD_STD DisplayUI, SDWORD, BSTR, BSTR, ptr VARIANT
        COM_INTERFACE_END
      endif
      ifndef __ISpeechVoiceStatus_INTERFACE_DEFINED__
        ifndef __ISpeechVoiceStatus_INTERFACE_DEFINED__
        __ISpeechVoiceStatus_INTERFACE_DEFINED__ equ <>
        endif
        externdef IID_ISpeechVoiceStatus:IID
        ;[...]
        COM_INTERFACE_BEG ISpeechVoiceStatus, IDispatch, <8BE47B07-57F6-11d2-9EEE-00C04F797396>
          COM_MTD_STD get_CurrentStreamNumber, ptr SDWORD
          COM_MTD_STD get_LastStreamNumberQueued, ptr SDWORD
          COM_MTD_STD get_LastHResult, ptr SDWORD
          COM_MTD_STD get_RunningState, ptr SpeechRunState
          COM_MTD_STD get_InputWordPosition, ptr SDWORD
          COM_MTD_STD get_InputWordLength, ptr SDWORD
          COM_MTD_STD get_InputSentencePosition, ptr SDWORD
          COM_MTD_STD get_InputSentenceLength, ptr SDWORD
          COM_MTD_STD get_LastBookmark, ptr BSTR
          COM_MTD_STD get_LastBookmarkId, ptr SDWORD
          COM_MTD_STD get_PhonemeId, ptr SWORD
          COM_MTD_STD get_VisemeId, ptr SWORD
        COM_INTERFACE_END
      endif
      ifndef ___ISpeechVoiceEvents_DISPINTERFACE_DEFINED__
        ifndef ___ISpeechVoiceEvents_DISPINTERFACE_DEFINED__
        ___ISpeechVoiceEvents_DISPINTERFACE_DEFINED__ equ <>
        endif
        externdef DIID__ISpeechVoiceEvents:IID
        ;[...]
        COM_INTERFACE_BEG _ISpeechVoiceEvents, IDispatch, <A372ACD1-3BEF-4bbd-8FFB-CB3E2B416AF8>
        COM_INTERFACE_END
      endif
      ifndef __ISpeechRecognizer_INTERFACE_DEFINED__
        ifndef __ISpeechRecognizer_INTERFACE_DEFINED__
        __ISpeechRecognizer_INTERFACE_DEFINED__ equ <>
        endif
        externdef IID_ISpeechRecognizer:IID
        ;[...]
        COM_INTERFACE_BEG ISpeechRecognizer, IDispatch, <2D5F1C0C-BD75-4b08-9478-3B11FEA2586C>
          COM_MTD_STD putref_Recognizer, ptr ISpeechObjectToken
          COM_MTD_STD get_Recognizer, ptr ptr ISpeechObjectToken
          COM_MTD_STD put_AllowAudioInputFormatChangesOnNextSet, VARIANT_BOOL
          COM_MTD_STD get_AllowAudioInputFormatChangesOnNextSet, ptr VARIANT_BOOL
          COM_MTD_STD putref_AudioInput, ptr ISpeechObjectToken
          COM_MTD_STD get_AudioInput, ptr ptr ISpeechObjectToken
          COM_MTD_STD putref_AudioInputStream, ptr ISpeechBaseStream
          COM_MTD_STD get_AudioInputStream, ptr ptr ISpeechBaseStream
          COM_MTD_STD get_IsShared, ptr VARIANT_BOOL
          COM_MTD_STD put_State, SpeechRecognizerState
          COM_MTD_STD get_State, ptr SpeechRecognizerState
          COM_MTD_STD get_Status, ptr ptr ISpeechRecognizerStatus
          COM_MTD_STD putref_Profile, ptr ISpeechObjectToken
          COM_MTD_STD get_Profile, ptr ptr ISpeechObjectToken
          COM_MTD_STD EmulateRecognition, VARIANT, ptr VARIANT, SDWORD
          COM_MTD_STD CreateRecoContext, ptr ptr ISpeechRecoContext
          COM_MTD_STD GetFormat, SpeechFormatType, ptr ptr ISpeechAudioFormat
          COM_MTD_STD SetPropertyNumber, BSTR, SDWORD, ptr VARIANT_BOOL
          COM_MTD_STD GetPropertyNumber, BSTR, ptr SDWORD, ptr VARIANT_BOOL
          COM_MTD_STD SetPropertyString, BSTR, BSTR, ptr VARIANT_BOOL
          COM_MTD_STD GetPropertyString, BSTR, ptr BSTR, ptr VARIANT_BOOL
          COM_MTD_STD IsUISupported, BSTR, ptr VARIANT, ptr VARIANT_BOOL
          COM_MTD_STD DisplayUI, SDWORD, BSTR, BSTR, ptr VARIANT
          COM_MTD_STD GetRecognizers, BSTR, BSTR, ptr ptr ISpeechObjectTokens
          COM_MTD_STD GetAudioInputs, BSTR, BSTR, ptr ptr ISpeechObjectTokens
          COM_MTD_STD GetProfiles, BSTR, BSTR, ptr ptr ISpeechObjectTokens
        COM_INTERFACE_END
      endif
      ifndef __ISpeechRecognizerStatus_INTERFACE_DEFINED__
        ifndef __ISpeechRecognizerStatus_INTERFACE_DEFINED__
        __ISpeechRecognizerStatus_INTERFACE_DEFINED__ equ <>
        endif
        externdef IID_ISpeechRecognizerStatus:IID
        ;[...]
        COM_INTERFACE_BEG ISpeechRecognizerStatus, IDispatch, <BFF9E781-53EC-484e-BB8A-0E1B5551E35C>
          COM_MTD_STD get_AudioStatus, ptr ptr ISpeechAudioStatus
          COM_MTD_STD get_CurrentStreamPosition, ptr VARIANT
          COM_MTD_STD get_CurrentStreamNumber, ptr SDWORD
          COM_MTD_STD get_NumberOfActiveRules, ptr SDWORD
          COM_MTD_STD get_ClsidEngine, ptr BSTR
          COM_MTD_STD get_SupportedLanguages, ptr VARIANT
        COM_INTERFACE_END
      endif
      ifndef __ISpeechRecoContext_INTERFACE_DEFINED__
        ifndef __ISpeechRecoContext_INTERFACE_DEFINED__
        __ISpeechRecoContext_INTERFACE_DEFINED__ equ <>
        endif
        externdef IID_ISpeechRecoContext:IID
        ;[...]
        COM_INTERFACE_BEG ISpeechRecoContext, IDispatch, <580AA49D-7E1E-4809-B8E2-57DA806104B8>
          COM_MTD_STD get_Recognizer, ptr ptr ISpeechRecognizer
          COM_MTD_STD get_AudioInputInterferenceStatus, ptr SpeechInterference
          COM_MTD_STD get_RequestedUIType, ptr BSTR
          COM_MTD_STD putref_Voice, ptr ISpeechVoice
          COM_MTD_STD get_Voice, ptr ptr ISpeechVoice
          COM_MTD_STD put_AllowVoiceFormatMatchingOnNextSet, VARIANT_BOOL
          COM_MTD_STD get_AllowVoiceFormatMatchingOnNextSet, ptr VARIANT_BOOL
          COM_MTD_STD put_VoicePurgeEvent, SpeechRecoEvents
          COM_MTD_STD get_VoicePurgeEvent, ptr SpeechRecoEvents
          COM_MTD_STD put_EventInterests, SpeechRecoEvents
          COM_MTD_STD get_EventInterests, ptr SpeechRecoEvents
          COM_MTD_STD put_CmdMaxAlternates, SDWORD
          COM_MTD_STD get_CmdMaxAlternates, ptr SDWORD
          COM_MTD_STD put_State, SpeechRecoContextState
          COM_MTD_STD get_State, ptr SpeechRecoContextState
          COM_MTD_STD put_RetainedAudio, SpeechRetainedAudioOptions
          COM_MTD_STD get_RetainedAudio, ptr SpeechRetainedAudioOptions
          COM_MTD_STD putref_RetainedAudioFormat, ptr ISpeechAudioFormat
          COM_MTD_STD get_RetainedAudioFormat, ptr ptr ISpeechAudioFormat
          COM_MTD_STD Pause
          COM_MTD_STD Resume
          COM_MTD_STD CreateGrammar, VARIANT, ptr ptr ISpeechRecoGrammar
          COM_MTD_STD CreateResultFromMemory, ptr VARIANT, ptr ptr ISpeechRecoResult
          COM_MTD_STD Bookmark, SpeechBookmarkOptions, VARIANT, VARIANT
          COM_MTD_STD SetAdaptationData, BSTR
        COM_INTERFACE_END
      endif
      ifndef __ISpeechRecoGrammar_INTERFACE_DEFINED__
        ifndef __ISpeechRecoGrammar_INTERFACE_DEFINED__
        __ISpeechRecoGrammar_INTERFACE_DEFINED__ equ <>
        endif
        externdef IID_ISpeechRecoGrammar:IID
        ;[...]
        COM_INTERFACE_BEG ISpeechRecoGrammar, IDispatch, <B6D6F79F-2158-4e50-B5BC-9A9CCD852A09>
          COM_MTD_STD get_Id, ptr VARIANT
          COM_MTD_STD get_RecoContext, ptr ptr ISpeechRecoContext
          COM_MTD_STD put_State, SpeechGrammarState
          COM_MTD_STD get_State, ptr SpeechGrammarState
          COM_MTD_STD get_Rules, ptr ptr ISpeechGrammarRules
          COM_MTD_STD Reset, SpeechLanguageId
          COM_MTD_STD CmdLoadFromFile, BSTR, SpeechLoadOption
          COM_MTD_STD CmdLoadFromObject, BSTR, BSTR, SpeechLoadOption
          COM_MTD_STD CmdLoadFromResource, SDWORD, VARIANT, VARIANT, SpeechLanguageId, SpeechLoadOption
          COM_MTD_STD CmdLoadFromMemory, VARIANT, SpeechLoadOption
          COM_MTD_STD CmdLoadFromProprietaryGrammar, BSTR, BSTR, VARIANT, SpeechLoadOption
          COM_MTD_STD CmdSetRuleState, BSTR, SpeechRuleState
          COM_MTD_STD CmdSetRuleIdState, SDWORD, SpeechRuleState
          COM_MTD_STD DictationLoad, BSTR, SpeechLoadOption
          COM_MTD_STD DictationUnload
          COM_MTD_STD DictationSetState, SpeechRuleState
          COM_MTD_STD SetWordSequenceData, BSTR, SDWORD, ptr ISpeechTextSelectionInformation
          COM_MTD_STD SetTextSelection, ptr ISpeechTextSelectionInformation
          COM_MTD_STD IsPronounceable, BSTR, ptr SpeechWordPronounceable
        COM_INTERFACE_END
      endif
      ifndef ___ISpeechRecoContextEvents_DISPINTERFACE_DEFINED__
        ifndef ___ISpeechRecoContextEvents_DISPINTERFACE_DEFINED__
        ___ISpeechRecoContextEvents_DISPINTERFACE_DEFINED__ equ <>
        endif
        externdef DIID__ISpeechRecoContextEvents:IID
        ;[...]
        COM_INTERFACE_BEG _ISpeechRecoContextEvents, IDispatch, <7B8FCB42-0E9D-4f00-A048-7B04D6179D3D>
        COM_INTERFACE_END
      endif
      ifndef __ISpeechGrammarRule_INTERFACE_DEFINED__
        ifndef __ISpeechGrammarRule_INTERFACE_DEFINED__
        __ISpeechGrammarRule_INTERFACE_DEFINED__ equ <>
        endif
        externdef IID_ISpeechGrammarRule:IID
        ;[...]
        COM_INTERFACE_BEG ISpeechGrammarRule, IDispatch, <AFE719CF-5DD1-44f2-999C-7A399F1CFCCC>
          COM_MTD_STD get_Attributes, ptr SpeechRuleAttributes
          COM_MTD_STD get_InitialState, ptr ptr ISpeechGrammarRuleState
          COM_MTD_STD get_Name, ptr BSTR
          COM_MTD_STD get_Id, ptr SDWORD
          COM_MTD_STD Clear
          COM_MTD_STD AddResource, BSTR, BSTR
          COM_MTD_STD AddState, ptr ptr ISpeechGrammarRuleState
        COM_INTERFACE_END
      endif
      ifndef __ISpeechGrammarRules_INTERFACE_DEFINED__
        ifndef __ISpeechGrammarRules_INTERFACE_DEFINED__
        __ISpeechGrammarRules_INTERFACE_DEFINED__ equ <>
        endif
        externdef IID_ISpeechGrammarRules:IID
        ;[...]
        COM_INTERFACE_BEG ISpeechGrammarRules, IDispatch, <6FFA3B44-FC2D-40d1-8AFC-32911C7F1AD1>
          COM_MTD_STD get_Count, ptr SDWORD
          COM_MTD_STD FindRule, VARIANT, ptr ptr ISpeechGrammarRule
          COM_MTD_STD Item, SDWORD, ptr ptr ISpeechGrammarRule
          COM_MTD_STD get__NewEnum, ptr ptr IUnknown
          COM_MTD_STD get_Dynamic, ptr VARIANT_BOOL
          COM_MTD_STD Add_, BSTR, SpeechRuleAttributes, SDWORD, ptr ptr ISpeechGrammarRule
          COM_MTD_STD Commit
          COM_MTD_STD CommitAndSave, ptr BSTR, ptr VARIANT
        COM_INTERFACE_END
      endif
      ifndef __ISpeechGrammarRuleState_INTERFACE_DEFINED__
        ifndef __ISpeechGrammarRuleState_INTERFACE_DEFINED__
        __ISpeechGrammarRuleState_INTERFACE_DEFINED__ equ <>
        endif
        externdef IID_ISpeechGrammarRuleState:IID
        ;[...]
        COM_INTERFACE_BEG ISpeechGrammarRuleState, IDispatch, <D4286F2C-EE67-45ae-B928-28D695362EDA>
          COM_MTD_STD get_Rule, ptr ptr ISpeechGrammarRule
          COM_MTD_STD get_Transitions, ptr ptr ISpeechGrammarRuleStateTransitions
          COM_MTD_STD AddWordTransition, ptr ISpeechGrammarRuleState, BSTR, BSTR, SpeechGrammarWordType, BSTR, SDWORD, ptr VARIANT, REAL4
          COM_MTD_STD AddRuleTransition, ptr ISpeechGrammarRuleState, ptr ISpeechGrammarRule, BSTR, SDWORD, ptr VARIANT, REAL4
          COM_MTD_STD AddSpecialTransition, ptr ISpeechGrammarRuleState, SpeechSpecialTransitionType, BSTR, SDWORD, ptr VARIANT, REAL4
        COM_INTERFACE_END
      endif
      ifndef __ISpeechGrammarRuleStateTransition_INTERFACE_DEFINED__
        ifndef __ISpeechGrammarRuleStateTransition_INTERFACE_DEFINED__
        __ISpeechGrammarRuleStateTransition_INTERFACE_DEFINED__ equ <>
        endif
        externdef IID_ISpeechGrammarRuleStateTransition:IID
        ;[...]
        COM_INTERFACE_BEG ISpeechGrammarRuleStateTransition, IDispatch, <CAFD1DB1-41D1-4a06-9863-E2E81DA17A9A>
          COM_MTD_STD get_Type, ptr SpeechGrammarRuleStateTransitionType
          COM_MTD_STD get_Text, ptr BSTR
          COM_MTD_STD get_Rule, ptr ptr ISpeechGrammarRule
          COM_MTD_STD get_Weight, ptr VARIANT
          COM_MTD_STD get_PropertyName, ptr BSTR
          COM_MTD_STD get_PropertyId, ptr SDWORD
          COM_MTD_STD get_PropertyValue, ptr VARIANT
          COM_MTD_STD get_NextState, ptr ptr ISpeechGrammarRuleState
        COM_INTERFACE_END
      endif
      ifndef __ISpeechGrammarRuleStateTransitions_INTERFACE_DEFINED__
        ifndef __ISpeechGrammarRuleStateTransitions_INTERFACE_DEFINED__
        __ISpeechGrammarRuleStateTransitions_INTERFACE_DEFINED__ equ <>
        endif
        externdef IID_ISpeechGrammarRuleStateTransitions:IID
        ;[...]
        COM_INTERFACE_BEG ISpeechGrammarRuleStateTransitions, IDispatch, <EABCE657-75BC-44a2-AA7F-C56476742963>
          COM_MTD_STD get_Count, ptr SDWORD
          COM_MTD_STD Item, SDWORD, ptr ptr ISpeechGrammarRuleStateTransition
          COM_MTD_STD get__NewEnum, ptr ptr IUnknown
        COM_INTERFACE_END
      endif
      ifndef __ISpeechTextSelectionInformation_INTERFACE_DEFINED__
        ifndef __ISpeechTextSelectionInformation_INTERFACE_DEFINED__
        __ISpeechTextSelectionInformation_INTERFACE_DEFINED__ equ <>
        endif
        externdef IID_ISpeechTextSelectionInformation:IID
        ;[...]
        COM_INTERFACE_BEG ISpeechTextSelectionInformation, IDispatch, <3B9C7E7A-6EEE-4DED-9092-11657279ADBE>
          COM_MTD_STD put_ActiveOffset, SDWORD
          COM_MTD_STD get_ActiveOffset, ptr SDWORD
          COM_MTD_STD put_ActiveLength, SDWORD
          COM_MTD_STD get_ActiveLength, ptr SDWORD
          COM_MTD_STD put_SelectionOffset, SDWORD
          COM_MTD_STD get_SelectionOffset, ptr SDWORD
          COM_MTD_STD put_SelectionLength, SDWORD
          COM_MTD_STD get_SelectionLength, ptr SDWORD
        COM_INTERFACE_END
      endif
      ifndef __ISpeechRecoResult_INTERFACE_DEFINED__
        ifndef __ISpeechRecoResult_INTERFACE_DEFINED__
        __ISpeechRecoResult_INTERFACE_DEFINED__ equ <>
        endif
        externdef IID_ISpeechRecoResult:IID
        ;[...]
        COM_INTERFACE_BEG ISpeechRecoResult, IDispatch, <ED2879CF-CED9-4ee6-A534-DE0191D5468D>
          COM_MTD_STD get_RecoContext, ptr ptr ISpeechRecoContext
          COM_MTD_STD get_Times, ptr ptr ISpeechRecoResultTimes
          COM_MTD_STD putref_AudioFormat, ptr ISpeechAudioFormat
          COM_MTD_STD get_AudioFormat, ptr ptr ISpeechAudioFormat
          COM_MTD_STD get_PhraseInfo, ptr ptr ISpeechPhraseInfo
          COM_MTD_STD Alternates, SDWORD, SDWORD, SDWORD, ptr ptr ISpeechPhraseAlternates
          COM_MTD_STD Audio, SDWORD, SDWORD, ptr ptr ISpeechMemoryStream
          COM_MTD_STD SpeakAudio, SDWORD, SDWORD, SpeechVoiceSpeakFlags, ptr SDWORD
          COM_MTD_STD SaveToMemory, ptr VARIANT
          COM_MTD_STD DiscardResultInfo, SpeechDiscardType
        COM_INTERFACE_END
      endif
      ifndef __ISpeechRecoResult2_INTERFACE_DEFINED__
        ifndef __ISpeechRecoResult2_INTERFACE_DEFINED__
        __ISpeechRecoResult2_INTERFACE_DEFINED__ equ <>
        endif
        externdef IID_ISpeechRecoResult2:IID
        ;[...]
        COM_INTERFACE_BEG ISpeechRecoResult2, ISpeechRecoResult, <8E0A246D-D3C8-45de-8657-04290C458C3C>
          COM_MTD_STD SetTextFeedback, BSTR, VARIANT_BOOL
        COM_INTERFACE_END
      endif
      ifndef __ISpeechRecoResultTimes_INTERFACE_DEFINED__
        ifndef __ISpeechRecoResultTimes_INTERFACE_DEFINED__
        __ISpeechRecoResultTimes_INTERFACE_DEFINED__ equ <>
        endif
        externdef IID_ISpeechRecoResultTimes:IID
        ;[...]
        COM_INTERFACE_BEG ISpeechRecoResultTimes, IDispatch, <62B3B8FB-F6E7-41be-BDCB-056B1C29EFC0>
          COM_MTD_STD get_StreamTime, ptr VARIANT
          COM_MTD_STD get_Length, ptr VARIANT
          COM_MTD_STD get_TickCount, ptr SDWORD
          COM_MTD_STD get_OffsetFromStart, ptr VARIANT
        COM_INTERFACE_END
      endif
      ifndef __ISpeechPhraseAlternate_INTERFACE_DEFINED__
        ifndef __ISpeechPhraseAlternate_INTERFACE_DEFINED__
        __ISpeechPhraseAlternate_INTERFACE_DEFINED__ equ <>
        endif
        externdef IID_ISpeechPhraseAlternate:IID
        ;[...]
        COM_INTERFACE_BEG ISpeechPhraseAlternate, IDispatch, <27864A2A-2B9F-4cb8-92D3-0D2722FD1E73>
          COM_MTD_STD get_RecoResult, ptr ptr ISpeechRecoResult
          COM_MTD_STD get_StartElementInResult, ptr SDWORD
          COM_MTD_STD get_NumberOfElementsInResult, ptr SDWORD
          COM_MTD_STD get_PhraseInfo, ptr ptr ISpeechPhraseInfo
          COM_MTD_STD Commit
        COM_INTERFACE_END
      endif
      ifndef __ISpeechPhraseAlternates_INTERFACE_DEFINED__
        ifndef __ISpeechPhraseAlternates_INTERFACE_DEFINED__
        __ISpeechPhraseAlternates_INTERFACE_DEFINED__ equ <>
        endif
        externdef IID_ISpeechPhraseAlternates:IID
        ;[...]
        COM_INTERFACE_BEG ISpeechPhraseAlternates, IDispatch, <B238B6D5-F276-4c3d-A6C1-2974801C3CC2>
          COM_MTD_STD get_Count, ptr SDWORD
          COM_MTD_STD Item, SDWORD, ptr ptr ISpeechPhraseAlternate
          COM_MTD_STD get__NewEnum, ptr ptr IUnknown
        COM_INTERFACE_END
      endif
      ifndef __ISpeechPhraseInfo_INTERFACE_DEFINED__
        ifndef __ISpeechPhraseInfo_INTERFACE_DEFINED__
        __ISpeechPhraseInfo_INTERFACE_DEFINED__ equ <>
        endif
        externdef IID_ISpeechPhraseInfo:IID
        ;[...]
        COM_INTERFACE_BEG ISpeechPhraseInfo, IDispatch, <961559CF-4E67-4662-8BF0-D93F1FCD61B3>
          COM_MTD_STD get_LanguageId, ptr SDWORD
          COM_MTD_STD get_GrammarId, ptr VARIANT
          COM_MTD_STD get_StartTime, ptr VARIANT
          COM_MTD_STD get_AudioStreamPosition, ptr VARIANT
          COM_MTD_STD get_AudioSizeBytes, ptr SDWORD
          COM_MTD_STD get_RetainedSizeBytes, ptr SDWORD
          COM_MTD_STD get_AudioSizeTime, ptr SDWORD
          COM_MTD_STD get_Rule, ptr ptr ISpeechPhraseRule
          COM_MTD_STD get_Properties, ptr ptr ISpeechPhraseProperties
          COM_MTD_STD get_Elements, ptr ptr ISpeechPhraseElements
          COM_MTD_STD get_Replacements, ptr ptr ISpeechPhraseReplacements
          COM_MTD_STD get_EngineId, ptr BSTR
          COM_MTD_STD get_EnginePrivateData, ptr VARIANT
          COM_MTD_STD SaveToMemory, ptr VARIANT
          COM_MTD_STD GetText, SDWORD, SDWORD, VARIANT_BOOL, ptr BSTR
          COM_MTD_STD GetDisplayAttributes, SDWORD, SDWORD, VARIANT_BOOL, ptr SpeechDisplayAttributes
        COM_INTERFACE_END
      endif
      ifndef __ISpeechPhraseElement_INTERFACE_DEFINED__
        ifndef __ISpeechPhraseElement_INTERFACE_DEFINED__
        __ISpeechPhraseElement_INTERFACE_DEFINED__ equ <>
        endif
        externdef IID_ISpeechPhraseElement:IID
        ;[...]
        COM_INTERFACE_BEG ISpeechPhraseElement, IDispatch, <E6176F96-E373-4801-B223-3B62C068C0B4>
          COM_MTD_STD get_AudioTimeOffset, ptr SDWORD
          COM_MTD_STD get_AudioSizeTime, ptr SDWORD
          COM_MTD_STD get_AudioStreamOffset, ptr SDWORD
          COM_MTD_STD get_AudioSizeBytes, ptr SDWORD
          COM_MTD_STD get_RetainedStreamOffset, ptr SDWORD
          COM_MTD_STD get_RetainedSizeBytes, ptr SDWORD
          COM_MTD_STD get_DisplayText, ptr BSTR
          COM_MTD_STD get_LexicalForm, ptr BSTR
          COM_MTD_STD get_Pronunciation, ptr VARIANT
          COM_MTD_STD get_DisplayAttributes, ptr SpeechDisplayAttributes
          COM_MTD_STD get_RequiredConfidence, ptr SpeechEngineConfidence
          COM_MTD_STD get_ActualConfidence, ptr SpeechEngineConfidence
          COM_MTD_STD get_EngineConfidence, ptr REAL4
        COM_INTERFACE_END
      endif
      ifndef __ISpeechPhraseElements_INTERFACE_DEFINED__
        ifndef __ISpeechPhraseElements_INTERFACE_DEFINED__
        __ISpeechPhraseElements_INTERFACE_DEFINED__ equ <>
        endif
        externdef IID_ISpeechPhraseElements:IID
        ;[...]
        COM_INTERFACE_BEG ISpeechPhraseElements, IDispatch, <0626B328-3478-467d-A0B3-D0853B93DDA3>
          COM_MTD_STD get_Count, ptr SDWORD
          COM_MTD_STD Item, SDWORD, ptr ptr ISpeechPhraseElement
          COM_MTD_STD get__NewEnum, ptr ptr IUnknown
        COM_INTERFACE_END
      endif
      ifndef __ISpeechPhraseReplacement_INTERFACE_DEFINED__
        ifndef __ISpeechPhraseReplacement_INTERFACE_DEFINED__
        __ISpeechPhraseReplacement_INTERFACE_DEFINED__ equ <>
        endif
        externdef IID_ISpeechPhraseReplacement:IID
        ;[...]
        COM_INTERFACE_BEG ISpeechPhraseReplacement, IDispatch, <2890A410-53A7-4fb5-94EC-06D4998E3D02>
          COM_MTD_STD get_DisplayAttributes, ptr SpeechDisplayAttributes
          COM_MTD_STD get_Text, ptr BSTR
          COM_MTD_STD get_FirstElement, ptr SDWORD
          COM_MTD_STD get_NumberOfElements, ptr SDWORD
        COM_INTERFACE_END
      endif
      ifndef __ISpeechPhraseReplacements_INTERFACE_DEFINED__
        ifndef __ISpeechPhraseReplacements_INTERFACE_DEFINED__
        __ISpeechPhraseReplacements_INTERFACE_DEFINED__ equ <>
        endif
        externdef IID_ISpeechPhraseReplacements:IID
        ;[...]
        COM_INTERFACE_BEG ISpeechPhraseReplacements, IDispatch, <38BC662F-2257-4525-959E-2069D2596C05>
          COM_MTD_STD get_Count, ptr SDWORD
          COM_MTD_STD Item, SDWORD, ptr ptr ISpeechPhraseReplacement
          COM_MTD_STD get__NewEnum, ptr ptr IUnknown
        COM_INTERFACE_END
      endif
      ifndef __ISpeechPhraseProperty_INTERFACE_DEFINED__
        ifndef __ISpeechPhraseProperty_INTERFACE_DEFINED__
        __ISpeechPhraseProperty_INTERFACE_DEFINED__ equ <>
        endif
        externdef IID_ISpeechPhraseProperty:IID
        ;[...]
        COM_INTERFACE_BEG ISpeechPhraseProperty, IDispatch, <CE563D48-961E-4732-A2E1-378A42B430BE>
          COM_MTD_STD get_Name, ptr BSTR
          COM_MTD_STD get_Id, ptr SDWORD
          COM_MTD_STD get_Value, ptr VARIANT
          COM_MTD_STD get_FirstElement, ptr SDWORD
          COM_MTD_STD get_NumberOfElements, ptr SDWORD
          COM_MTD_STD get_EngineConfidence, ptr REAL4
          COM_MTD_STD get_Confidence, ptr SpeechEngineConfidence
          COM_MTD_STD get_Parent, ptr ptr ISpeechPhraseProperty
          COM_MTD_STD get_Children, ptr ptr ISpeechPhraseProperties
        COM_INTERFACE_END
      endif
      ifndef __ISpeechPhraseProperties_INTERFACE_DEFINED__
        ifndef __ISpeechPhraseProperties_INTERFACE_DEFINED__
        __ISpeechPhraseProperties_INTERFACE_DEFINED__ equ <>
        endif
        externdef IID_ISpeechPhraseProperties:IID
        ;[...]
        COM_INTERFACE_BEG ISpeechPhraseProperties, IDispatch, <08166B47-102E-4b23-A599-BDB98DBFD1F4>
          COM_MTD_STD get_Count, ptr SDWORD
          COM_MTD_STD Item, SDWORD, ptr ptr ISpeechPhraseProperty
          COM_MTD_STD get__NewEnum, ptr ptr IUnknown
        COM_INTERFACE_END
      endif
      ifndef __ISpeechPhraseRule_INTERFACE_DEFINED__
        ifndef __ISpeechPhraseRule_INTERFACE_DEFINED__
        __ISpeechPhraseRule_INTERFACE_DEFINED__ equ <>
        endif
        externdef IID_ISpeechPhraseRule:IID
        ;[...]
        COM_INTERFACE_BEG ISpeechPhraseRule, IDispatch, <A7BFE112-A4A0-48d9-B602-C313843F6964>
          COM_MTD_STD get_Name, ptr BSTR
          COM_MTD_STD get_Id, ptr SDWORD
          COM_MTD_STD get_FirstElement, ptr SDWORD
          COM_MTD_STD get_NumberOfElements, ptr SDWORD
          COM_MTD_STD get_Parent, ptr ptr ISpeechPhraseRule
          COM_MTD_STD get_Children, ptr ptr ISpeechPhraseRules
          COM_MTD_STD get_Confidence, ptr SpeechEngineConfidence
          COM_MTD_STD get_EngineConfidence, ptr REAL4
        COM_INTERFACE_END
      endif
      ifndef __ISpeechPhraseRules_INTERFACE_DEFINED__
        ifndef __ISpeechPhraseRules_INTERFACE_DEFINED__
        __ISpeechPhraseRules_INTERFACE_DEFINED__ equ <>
        endif
        externdef IID_ISpeechPhraseRules:IID
        ;[...]
        COM_INTERFACE_BEG ISpeechPhraseRules, IDispatch, <9047D593-01DD-4b72-81A3-E4A0CA69F407>
          COM_MTD_STD get_Count, ptr SDWORD
          COM_MTD_STD Item, SDWORD, ptr ptr ISpeechPhraseRule
          COM_MTD_STD get__NewEnum, ptr ptr IUnknown
        COM_INTERFACE_END
      endif
      ifndef __ISpeechLexicon_INTERFACE_DEFINED__
        ifndef __ISpeechLexicon_INTERFACE_DEFINED__
        __ISpeechLexicon_INTERFACE_DEFINED__ equ <>
        endif
        externdef IID_ISpeechLexicon:IID
        ;[...]
        COM_INTERFACE_BEG ISpeechLexicon, IDispatch, <3DA7627A-C7AE-4b23-8708-638C50362C25>
          COM_MTD_STD get_GenerationId, ptr SDWORD
          COM_MTD_STD GetWords, SpeechLexiconType, ptr SDWORD, ptr ptr ISpeechLexiconWords
          COM_MTD_STD AddPronunciation, BSTR, SpeechLanguageId, SpeechPartOfSpeech, BSTR
          COM_MTD_STD AddPronunciationByPhoneIds, BSTR, SpeechLanguageId, SpeechPartOfSpeech, ptr VARIANT
          COM_MTD_STD RemovePronunciation, BSTR, SpeechLanguageId, SpeechPartOfSpeech, BSTR
          COM_MTD_STD RemovePronunciationByPhoneIds, BSTR, SpeechLanguageId, SpeechPartOfSpeech, ptr VARIANT
          COM_MTD_STD GetPronunciations, BSTR, SpeechLanguageId, SpeechLexiconType, ptr ptr ISpeechLexiconPronunciations
          COM_MTD_STD GetGenerationChange, ptr SDWORD, ptr ptr ISpeechLexiconWords
        COM_INTERFACE_END
      endif
      ifndef __ISpeechLexiconWords_INTERFACE_DEFINED__
        ifndef __ISpeechLexiconWords_INTERFACE_DEFINED__
        __ISpeechLexiconWords_INTERFACE_DEFINED__ equ <>
        endif
        externdef IID_ISpeechLexiconWords:IID
        ;[...]
        COM_INTERFACE_BEG ISpeechLexiconWords, IDispatch, <8D199862-415E-47d5-AC4F-FAA608B424E6>
          COM_MTD_STD get_Count, ptr SDWORD
          COM_MTD_STD Item, SDWORD, ptr ptr ISpeechLexiconWord
          COM_MTD_STD get__NewEnum, ptr ptr IUnknown
        COM_INTERFACE_END
      endif
      ifndef __ISpeechLexiconWord_INTERFACE_DEFINED__
        ifndef __ISpeechLexiconWord_INTERFACE_DEFINED__
        __ISpeechLexiconWord_INTERFACE_DEFINED__ equ <>
        endif
        externdef IID_ISpeechLexiconWord:IID
        ;[...]
        COM_INTERFACE_BEG ISpeechLexiconWord, IDispatch, <4E5B933C-C9BE-48ed-8842-1EE51BB1D4FF>
          COM_MTD_STD get_LangId, ptr SpeechLanguageId
          COM_MTD_STD get_Type, ptr SpeechWordType
          COM_MTD_STD get_Word, ptr BSTR
          COM_MTD_STD get_Pronunciations, ptr ptr ISpeechLexiconPronunciations
        COM_INTERFACE_END
      endif
      ifndef __ISpeechLexiconPronunciations_INTERFACE_DEFINED__
        ifndef __ISpeechLexiconPronunciations_INTERFACE_DEFINED__
        __ISpeechLexiconPronunciations_INTERFACE_DEFINED__ equ <>
        endif
        externdef IID_ISpeechLexiconPronunciations:IID
        ;[...]
        COM_INTERFACE_BEG ISpeechLexiconPronunciations, IDispatch, <72829128-5682-4704-A0D4-3E2BB6F2EAD3>
          COM_MTD_STD get_Count, ptr SDWORD
          COM_MTD_STD Item, SDWORD, ptr ptr ISpeechLexiconPronunciation
          COM_MTD_STD get__NewEnum, ptr ptr IUnknown
        COM_INTERFACE_END
      endif
      ifndef __ISpeechLexiconPronunciation_INTERFACE_DEFINED__
        ifndef __ISpeechLexiconPronunciation_INTERFACE_DEFINED__
        __ISpeechLexiconPronunciation_INTERFACE_DEFINED__ equ <>
        endif
        externdef IID_ISpeechLexiconPronunciation:IID
        ;[...]
        COM_INTERFACE_BEG ISpeechLexiconPronunciation, IDispatch, <95252C5D-9E43-4f4a-9899-48EE73352F9F>
          COM_MTD_STD get_Type, ptr SpeechLexiconType
          COM_MTD_STD get_LangId, ptr SpeechLanguageId
          COM_MTD_STD get_PartOfSpeech, ptr SpeechPartOfSpeech
          COM_MTD_STD get_PhoneIds, ptr VARIANT
          COM_MTD_STD get_Symbolic, ptr BSTR
        COM_INTERFACE_END
      endif
      ifndef __SpeechStringConstants_MODULE_DEFINED__
        ifndef __SpeechStringConstants_MODULE_DEFINED__
        __SpeechStringConstants_MODULE_DEFINED__ equ <>
        endif
      endif
      ifndef __SpeechConstants_MODULE_DEFINED__
        ifndef __SpeechConstants_MODULE_DEFINED__
        __SpeechConstants_MODULE_DEFINED__ equ <>
        endif
        Speech_Max_Word_Length equ SP_MAX_WORD_LENGTH
        Speech_Max_Pron_Length equ SP_MAX_PRON_LENGTH
        Speech_StreamPos_Asap equ SP_STREAMPOS_ASAP
        Speech_StreamPos_RealTime equ SP_STREAMPOS_REALTIME
        SpeechAllElements equ SPPR_ALL_ELEMENTS
      endif
      ifndef __ISpeechXMLRecoResult_INTERFACE_DEFINED__
        ifndef __ISpeechXMLRecoResult_INTERFACE_DEFINED__
        __ISpeechXMLRecoResult_INTERFACE_DEFINED__ equ <>
        endif
        externdef IID_ISpeechXMLRecoResult:IID
        ;[...]
        COM_INTERFACE_BEG ISpeechXMLRecoResult, ISpeechRecoResult, <AAEC54AF-8F85-4924-944D-B79D39D72E19>
          COM_MTD_STD GetXMLResult, SPXMLRESULTOPTIONS, ptr BSTR
          COM_MTD_STD GetXMLErrorInfo, ptr SDWORD, ptr BSTR, ptr BSTR, ptr BSTR, ptr SDWORD, ptr VARIANT_BOOL
        COM_INTERFACE_END
      endif
      ifndef __ISpeechRecoResultDispatch_INTERFACE_DEFINED__
        ifndef __ISpeechRecoResultDispatch_INTERFACE_DEFINED__
        __ISpeechRecoResultDispatch_INTERFACE_DEFINED__ equ <>
        endif
        externdef IID_ISpeechRecoResultDispatch:IID
        ;[...]
        COM_INTERFACE_BEG ISpeechRecoResultDispatch, IDispatch, <6D60EB64-ACED-40a6-BBF3-4E557F71DEE2>
          COM_MTD_STD get_RecoContext, ptr ptr ISpeechRecoContext
          COM_MTD_STD get_Times, ptr ptr ISpeechRecoResultTimes
          COM_MTD_STD putref_AudioFormat, ptr ISpeechAudioFormat
          COM_MTD_STD get_AudioFormat, ptr ptr ISpeechAudioFormat
          COM_MTD_STD get_PhraseInfo, ptr ptr ISpeechPhraseInfo
          COM_MTD_STD Alternates, SDWORD, SDWORD, SDWORD, ptr ptr ISpeechPhraseAlternates
          COM_MTD_STD Audio, SDWORD, SDWORD, ptr ptr ISpeechMemoryStream
          COM_MTD_STD SpeakAudio, SDWORD, SDWORD, SpeechVoiceSpeakFlags, ptr SDWORD
          COM_MTD_STD SaveToMemory, ptr VARIANT
          COM_MTD_STD DiscardResultInfo, SpeechDiscardType
          COM_MTD_STD GetXMLResult, SPXMLRESULTOPTIONS, ptr BSTR
          COM_MTD_STD GetXMLErrorInfo, ptr SDWORD, ptr BSTR, ptr BSTR, ptr BSTR, ptr HRESULT, ptr VARIANT_BOOL
          COM_MTD_STD SetTextFeedback, BSTR, VARIANT_BOOL
        COM_INTERFACE_END
      endif
      ifndef __ISpeechPhraseInfoBuilder_INTERFACE_DEFINED__
        ifndef __ISpeechPhraseInfoBuilder_INTERFACE_DEFINED__
        __ISpeechPhraseInfoBuilder_INTERFACE_DEFINED__ equ <>
        endif
        externdef IID_ISpeechPhraseInfoBuilder:IID
        ;[...]
        COM_INTERFACE_BEG ISpeechPhraseInfoBuilder, IDispatch, <3B151836-DF3A-4E0A-846C-D2ADC9334333>
          COM_MTD_STD RestorePhraseFromMemory, ptr VARIANT, ptr ptr ISpeechPhraseInfo
        COM_INTERFACE_END
      endif
      ifndef __ISpeechPhoneConverter_INTERFACE_DEFINED__
        ifndef __ISpeechPhoneConverter_INTERFACE_DEFINED__
        __ISpeechPhoneConverter_INTERFACE_DEFINED__ equ <>
        endif
        externdef IID_ISpeechPhoneConverter:IID
        ;[...]
        COM_INTERFACE_BEG ISpeechPhoneConverter, IDispatch, <C3E4F353-433F-43d6-89A1-6A62A7054C3D>
          COM_MTD_STD get_LanguageId, ptr SpeechLanguageId
          COM_MTD_STD put_LanguageId, SpeechLanguageId
          COM_MTD_STD PhoneToId, BSTR, ptr VARIANT
          COM_MTD_STD IdToPhone, VARIANT, ptr BSTR
        COM_INTERFACE_END
      endif
      externdef CLSID_SpNotifyTranslator:CLSID
      ;[...]
      externdef CLSID_SpObjectTokenCategory:CLSID
      externdef CLSID_SpObjectToken:CLSID
      externdef CLSID_SpResourceManager:CLSID
      externdef CLSID_SpStreamFormatConverter:CLSID
      externdef CLSID_SpMMAudioEnum:CLSID
      externdef CLSID_SpMMAudioIn:CLSID
      externdef CLSID_SpMMAudioOut:CLSID
      externdef CLSID_SpStream:CLSID
      externdef CLSID_SpVoice:CLSID
      externdef CLSID_SpSharedRecoContext:CLSID
      externdef CLSID_SpInprocRecognizer:CLSID
      externdef CLSID_SpSharedRecognizer:CLSID
      externdef CLSID_SpLexicon:CLSID
      externdef CLSID_SpUnCompressedLexicon:CLSID
      externdef CLSID_SpCompressedLexicon:CLSID
      externdef CLSID_SpShortcut:CLSID
      externdef CLSID_SpPhoneConverter:CLSID
      externdef CLSID_SpPhoneticAlphabetConverter:CLSID
      externdef CLSID_SpNullPhoneConverter:CLSID
      externdef CLSID_SpTextSelectionInformation:CLSID
      externdef CLSID_SpPhraseInfoBuilder:CLSID
      externdef CLSID_SpAudioFormat:CLSID
      externdef CLSID_SpWaveFormatEx:CLSID
      externdef CLSID_SpInProcRecoContext:CLSID
      externdef CLSID_SpCustomStream:CLSID
      externdef CLSID_SpFileStream:CLSID
      externdef CLSID_SpMemoryStream:CLSID
    endif
  endif
  externdef __MIDL_itf_sapi53_0000_0047_v0_0_c_ifspec:RPC_IF_HANDLE
  externdef __MIDL_itf_sapi53_0000_0047_v0_0_s_ifspec:RPC_IF_HANDLE
  ;[...]
endif
