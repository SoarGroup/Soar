//
//  MiscTests.cpp
//  Soar-xcode
//
//  Created by Alex Turner on 6/27/15.
//  Copyright © 2015 University of Michigan – Soar Group. All rights reserved.
//

#include "MiscTests.hpp"

#include "portability.h"
#include "Export.h"

#include "soar_rand.h"
#include "soar_instance.h"
#include "sml_Utils.h"
#include "sml_Client.h"
#include "sml_Names.h"

#include <atomic>
#include <string>
#include <thread>
#include <iostream>
#include <fstream>

#include "SoarHelper.hpp"
#include "handlers.hpp"

void MiscTests::source(const std::string& file)
{
	agent->LoadProductions(SoarHelper::GetResource(file).c_str());
	assertTrue_msg(agent->GetLastErrorDescription(), agent->GetLastCommandLineResult());
}

void MiscTests::testInstiationDeallocationStackOverflow()
{
	source("count-and-die.soar");
	agent->ExecuteCommandLine("w 0");
	kernel->RunAllAgentsForever();
	SoarHelper::init_check_to_find_refcount_leaks(agent);
}

void MiscTests::testGDS_Failed_Justification_Crash()
{
    source("testGDS_Failed_Justification_Crash.soar");
    agent->ExecuteCommandLine("w 0");
    kernel->RunAllAgentsForever();
    SoarHelper::init_check_to_find_refcount_leaks(agent);
}
void MiscTests::testIsupported_Smem_Chunk_Crash()
{
    source("testIsupported_Smem_Chunk_Crash.soar");
    agent->ExecuteCommandLine("w 0");
    kernel->RunAllAgentsForever();
    SoarHelper::init_check_to_find_refcount_leaks(agent);
}
void MiscTests::testNegated_Operator_Crash()
{
    source("testNegated_Operator_Crash.soar");
    agent->ExecuteCommandLine("w 0");
    kernel->RunAllAgentsForever();
    SoarHelper::init_check_to_find_refcount_leaks(agent);
}
void MiscTests::testOp_Augmentation_Crash()
{
    source("testOp_Augmentation_Crash.soar");
    agent->ExecuteCommandLine("w 0");
    kernel->RunAllAgentsForever();
    SoarHelper::init_check_to_find_refcount_leaks(agent);
}

void MiscTests::test_clog()
{
	agent->ExecuteCommandLine("clog clog-test.txt");
	assertTrue_msg("clog clog-test.txt", agent->GetLastCommandLineResult());
	agent->ExecuteCommandLine("watch 5");
	assertTrue_msg("watch 5", agent->GetLastCommandLineResult());
	agent->RunSelf(5);
	agent->InitSoar();
	agent->RunSelf(5);

	tearDown(false);
	setUp();

	assertTrue(agent != NULL);
	agent->ExecuteCommandLine("clog clog-test.txt");
	assertTrue_msg("clog clog-test.txt", agent->GetLastCommandLineResult());
	agent->ExecuteCommandLine("watch 5");
	assertTrue_msg("watch 5", agent->GetLastCommandLineResult());
	agent->RunSelf(5);
	agent->InitSoar();
	agent->RunSelf(5);
	agent->ExecuteCommandLine("clog --close");
	remove("clog-test.txt");
	SoarHelper::init_check_to_find_refcount_leaks(agent);
}

void MiscTests::test_gp()
{
	source("testgp.soar");

	agent->ExecuteCommandLine("gp {gp*test10 (state <s> ^operator <o> + ^someflag [ <var> true false ] ^<< [ a1 a2 a3 a4 a5] [a6 a7 a8 a9 a10] >> << [v1 v2 v3] [v4 v5 v6] [v7 v8 v9 v10] >>) (<o> ^name foo ^att [ val1 1.3 |another val| |\\|another val\\|| ] ^[ att1 att2 att3 att4 att5] [val1 val2 val3 val4 <var>]) --> (<s> ^[<var> att] <var>) }");
	assertTrue_msg("valid but too large (540000) gp production didn't fail", agent->GetLastCommandLineResult() == false);

	agent->ExecuteCommandLine("gp {gp*fail1 (state <s> ^att []) --> (<s> ^operator <o> = 5) }");
	assertTrue_msg("'need at least one value in list' didn't fail", agent->GetLastCommandLineResult() == false);

	agent->ExecuteCommandLine("gp {gp*fail2 (state <s> ^[att1 att2][val1 val2]) --> (<s> ^operator <o> = 5) }");
	assertTrue_msg("'need space between value lists' didn't fail", agent->GetLastCommandLineResult() == false);

	agent->ExecuteCommandLine("gp {gp*fail3 (state <s> ^foo bar[) --> (<s> ^foo bar) }");
	assertTrue_msg("'unmatched [' didn't fail", agent->GetLastCommandLineResult() == false);
	SoarHelper::init_check_to_find_refcount_leaks(agent);
}

void MiscTests::test_echo()
{
	agent->ExecuteCommandLine("echo sp \\{my*prod"); // bug 987
	assertTrue_msg("bug 987", agent->GetLastCommandLineResult());

	agent->ExecuteCommandLine("echo \"#########################################################\""); // bug 1013
	assertTrue_msg("bug 1013", agent->GetLastCommandLineResult());

	agent->ExecuteCommandLine("echo \\\"");
	assertTrue_msg("quote", agent->GetLastCommandLineResult());

	agent->ExecuteCommandLine("echo [");
	assertTrue_msg("left brace", agent->GetLastCommandLineResult());

	agent->ExecuteCommandLine("echo ]");
	assertTrue_msg("right brace", agent->GetLastCommandLineResult());

	agent->ExecuteCommandLine("echo \\{");
	assertTrue_msg("left bracket", agent->GetLastCommandLineResult());

	agent->ExecuteCommandLine("echo }");
	assertTrue_msg("right bracket", agent->GetLastCommandLineResult());

	agent->ExecuteCommandLine("echo <");
	assertTrue_msg("less than", agent->GetLastCommandLineResult());

	agent->ExecuteCommandLine("echo >");
	assertTrue_msg("greater than", agent->GetLastCommandLineResult());

	agent->ExecuteCommandLine("echo |#|");
	assertTrue_msg("pound in pipes", agent->GetLastCommandLineResult());

	agent->ExecuteCommandLine("echo ~!@#$%^&*()_+`1234567890-=\\:,.?/");
	assertTrue_msg("misc chars", agent->GetLastCommandLineResult());
}

void MiscTests::test_ls()
{
	agent->ExecuteCommandLine("ls pci");
	assertTrue(!agent->GetLastCommandLineResult());
}

void MiscTests::test_stats()
{
	sml::ClientAnalyzedXML stats;
	agent->ExecuteCommandLineXML("stats", &stats);
	assertTrue(agent->GetLastCommandLineResult());

	assertEquals(stats.GetArgInt(sml::sml_Names::kParamStatsProductionCountDefault, -1), 0);
	assertEquals(stats.GetArgInt(sml::sml_Names::kParamStatsProductionCountUser, -1), 0);
	assertEquals(stats.GetArgInt(sml::sml_Names::kParamStatsProductionCountChunk, -1), 0);
	assertEquals(stats.GetArgInt(sml::sml_Names::kParamStatsProductionCountJustification, -1), 0);
	assertEquals(stats.GetArgInt(sml::sml_Names::kParamStatsCycleCountDecision, -1), 0);
	assertEquals(stats.GetArgInt(sml::sml_Names::kParamStatsCycleCountElaboration, -1), 0);
	assertEquals(stats.GetArgInt(sml::sml_Names::kParamStatsCycleCountInnerElaboration, -1), 0);
	assertEquals(stats.GetArgInt(sml::sml_Names::kParamStatsProductionFiringCount, -1), 0);
    assertEquals(stats.GetArgInt(sml::sml_Names::kParamStatsWmeCountAddition, -1), 13);
	assertEquals(stats.GetArgInt(sml::sml_Names::kParamStatsWmeCount, -1), 13);
	assertEquals(stats.GetArgFloat(sml::sml_Names::kParamStatsWmeCountAverage, -1), 0);
	assertEquals(stats.GetArgInt(sml::sml_Names::kParamStatsWmeCountMax, -1), 0);
	assertEquals(stats.GetArgFloat(sml::sml_Names::kParamStatsKernelCPUTime, -1), 0);
	assertEquals(stats.GetArgFloat(sml::sml_Names::kParamStatsTotalCPUTime, -1), 0);
	assertEquals(stats.GetArgFloat(sml::sml_Names::kParamStatsPhaseTimeInputPhase, -1), 0);
	assertEquals(stats.GetArgFloat(sml::sml_Names::kParamStatsPhaseTimeProposePhase, -1), 0);
	assertEquals(stats.GetArgFloat(sml::sml_Names::kParamStatsPhaseTimeDecisionPhase, -1), 0);
	assertEquals(stats.GetArgFloat(sml::sml_Names::kParamStatsPhaseTimeApplyPhase, -1), 0);
	assertEquals(stats.GetArgFloat(sml::sml_Names::kParamStatsPhaseTimeOutputPhase, -1), 0);
	assertEquals(stats.GetArgFloat(sml::sml_Names::kParamStatsPhaseTimePreferencePhase, -1), 0);
	assertEquals(stats.GetArgFloat(sml::sml_Names::kParamStatsPhaseTimeWorkingMemoryPhase, -1), 0);
	assertEquals(stats.GetArgFloat(sml::sml_Names::kParamStatsMonitorTimeInputPhase, -1), 0);
	assertEquals(stats.GetArgFloat(sml::sml_Names::kParamStatsMonitorTimeProposePhase, -1), 0);
	assertEquals(stats.GetArgFloat(sml::sml_Names::kParamStatsMonitorTimeDecisionPhase, -1), 0);
	assertEquals(stats.GetArgFloat(sml::sml_Names::kParamStatsMonitorTimeApplyPhase, -1), 0);
	assertEquals(stats.GetArgFloat(sml::sml_Names::kParamStatsMonitorTimeOutputPhase, -1), 0);
	assertEquals(stats.GetArgFloat(sml::sml_Names::kParamStatsMonitorTimePreferencePhase, -1), 0);
	assertEquals(stats.GetArgFloat(sml::sml_Names::kParamStatsMonitorTimeWorkingMemoryPhase, -1), 0);
	assertEquals(stats.GetArgFloat(sml::sml_Names::kParamStatsInputFunctionTime, -1), 0);
	assertEquals(stats.GetArgFloat(sml::sml_Names::kParamStatsOutputFunctionTime, -1), 0);
#ifdef DETAILED_TIMING_STATS
	assertEquals(stats.GetArgFloat(sml::sml_Names::kParamStatsMatchTimeInputPhase, -1), 0);
	assertEquals(stats.GetArgFloat(sml::sml_Names::kParamStatsMatchTimePreferencePhase, -1), 0);
	assertEquals(stats.GetArgFloat(sml::sml_Names::kParamStatsMatchTimeWorkingMemoryPhase, -1), 0);
	assertEquals(stats.GetArgFloat(sml::sml_Names::kParamStatsMatchTimeOutputPhase, -1), 0);
	assertEquals(stats.GetArgFloat(sml::sml_Names::kParamStatsMatchTimeDecisionPhase, -1), 0);
	assertEquals(stats.GetArgFloat(sml::sml_Names::kParamStatsMatchTimeProposePhase, -1), 0);
	assertEquals(stats.GetArgFloat(sml::sml_Names::kParamStatsMatchTimeApplyPhase, -1), 0);
	assertEquals(stats.GetArgFloat(sml::sml_Names::kParamStatsOwnershipTimeInputPhase, -1), 0);
	assertEquals(stats.GetArgFloat(sml::sml_Names::kParamStatsOwnershipTimePreferencePhase, -1), 0);
	assertEquals(stats.GetArgFloat(sml::sml_Names::kParamStatsOwnershipTimeWorkingMemoryPhase, -1), 0);
	assertEquals(stats.GetArgFloat(sml::sml_Names::kParamStatsOwnershipTimeOutputPhase, -1), 0);
	assertEquals(stats.GetArgFloat(sml::sml_Names::kParamStatsOwnershipTimeDecisionPhase, -1), 0);
	assertEquals(stats.GetArgFloat(sml::sml_Names::kParamStatsOwnershipTimeProposePhase, -1), 0);
	assertEquals(stats.GetArgFloat(sml::sml_Names::kParamStatsOwnershipTimeApplyPhase, -1), 0);
	assertEquals(stats.GetArgFloat(sml::sml_Names::kParamStatsChunkingTimeInputPhase, -1), 0);
	assertEquals(stats.GetArgFloat(sml::sml_Names::kParamStatsChunkingTimePreferencePhase, -1), 0);
	assertEquals(stats.GetArgFloat(sml::sml_Names::kParamStatsChunkingTimeWorkingMemoryPhase, -1), 0);
	assertEquals(stats.GetArgFloat(sml::sml_Names::kParamStatsChunkingTimeOutputPhase, -1), 0);
	assertEquals(stats.GetArgFloat(sml::sml_Names::kParamStatsChunkingTimeDecisionPhase, -1), 0);
	assertEquals(stats.GetArgFloat(sml::sml_Names::kParamStatsChunkingTimeProposePhase, -1), 0);
	assertEquals(stats.GetArgFloat(sml::sml_Names::kParamStatsChunkingTimeApplyPhase, -1), 0);
	assertEquals(stats.GetArgFloat(sml::sml_Names::kParamStatsGDSTimeInputPhase, -1), 0);
	assertEquals(stats.GetArgFloat(sml::sml_Names::kParamStatsGDSTimePreferencePhase, -1), 0);
	assertEquals(stats.GetArgFloat(sml::sml_Names::kParamStatsGDSTimeWorkingMemoryPhase, -1), 0);
	assertEquals(stats.GetArgFloat(sml::sml_Names::kParamStatsGDSTimeOutputPhase, -1), 0);
	assertEquals(stats.GetArgFloat(sml::sml_Names::kParamStatsGDSTimeDecisionPhase, -1), 0);
	assertEquals(stats.GetArgFloat(sml::sml_Names::kParamStatsGDSTimeProposePhase, -1), 0);
	assertEquals(stats.GetArgFloat(sml::sml_Names::kParamStatsGDSTimeApplyPhase, -1), 0);
#endif
	assertEquals(stats.GetArgInt(sml::sml_Names::kParamStatsMaxDecisionCycleTimeCycle, -1), 0);
	assertEquals(stats.GetArgFloat(sml::sml_Names::kParamStatsMaxDecisionCycleTimeValueSec, -1), 0);
	assertEquals(stats.GetArgInt(sml::sml_Names::kParamStatsMaxDecisionCycleTimeValueUSec, -1), 0);
	assertEquals(stats.GetArgInt(sml::sml_Names::kParamStatsMaxDecisionCycleWMChangesCycle, -1), 0);
	assertEquals(stats.GetArgInt(sml::sml_Names::kParamStatsMaxDecisionCycleWMChangesValue, -1), 0);
	assertEquals(stats.GetArgInt(sml::sml_Names::kParamStatsMaxDecisionCycleFireCountCycle, -1), 0);
	assertEquals(stats.GetArgInt(sml::sml_Names::kParamStatsMaxDecisionCycleFireCountValue, -1), 0);

	agent->ExecuteCommandLine("stats -t");
	assertTrue(agent->GetLastCommandLineResult());
	agent->RunSelf(10);
	std::string res = agent->ExecuteCommandLine("stats -c");
	assertTrue(!res.empty());

	agent->ExecuteCommandLine("stats -t");
	assertTrue(agent->GetLastCommandLineResult());
	agent->RunSelf(10);
	res = agent->ExecuteCommandLine("stats -c");
	assertTrue(!res.empty());

	agent->ExecuteCommandLine("stats -T");
	assertTrue(agent->GetLastCommandLineResult());
	agent->RunSelf(10);
	res = agent->ExecuteCommandLine("stats -c");
	assertTrue(res.empty());

	agent->ExecuteCommandLine("stats -t");
	assertTrue(agent->GetLastCommandLineResult());
	agent->RunSelf(10);
	res = agent->ExecuteCommandLine("stats -c");
	assertTrue(!res.empty());

	agent->ExecuteCommandLine("stats -T");
	assertTrue(agent->GetLastCommandLineResult());
}

void MiscTests::testWrongAgentWmeFunctions()
{
	sml::Agent* agent2 = 0;
	agent2 = kernel->CreateAgent("soar2");
	assertTrue(agent2 != NULL);

	sml::Identifier* il1 = agent->GetInputLink();
	sml::Identifier* il2 = agent2->GetInputLink();

	sml::Identifier* foo1 = il1->CreateIdWME("foo");
	sml::Identifier* foo2 = il2->CreateIdWME("foo");

	assertTrue(agent->CreateStringWME(foo2, "fail", "fail") == 0);
	assertTrue(agent->CreateIntWME(foo2, "fail", 1) == 0);
	assertTrue(agent->CreateFloatWME(foo2, "fail", 1.0f) == 0);
	assertTrue(agent->CreateIdWME(foo2, "fail") == 0);
	assertTrue(agent->CreateSharedIdWME(foo2, "fail", il1) == 0);
	assertTrue(agent->DestroyWME(foo2) == 0);

	assertTrue(agent2->CreateStringWME(foo1, "fail", "fail") == 0);
	assertTrue(agent2->CreateIntWME(foo1, "fail", 1) == 0);
	assertTrue(agent2->CreateFloatWME(foo1, "fail", 1.0f) == 0);
	assertTrue(agent2->CreateIdWME(foo1, "fail") == 0);
	assertTrue(agent2->CreateSharedIdWME(foo1, "fail", il2) == 0);
	assertTrue(agent2->DestroyWME(foo1) == 0);

	SoarHelper::init_check_to_find_refcount_leaks(agent);
	SoarHelper::init_check_to_find_refcount_leaks(agent2);
	kernel->DestroyAgent(agent2);

}

void MiscTests::testRegression370()
{
	source("testRegression370.soar");
	agent->RunSelf(5000);
	SoarHelper::init_check_to_find_refcount_leaks(agent);
}

void MiscTests::testRHSRand()
{
	kernel->AddRhsFunction("failed", Handlers::MyRhsFunctionFailureHandler, 0) ;
	source("testRHSRand.soar");
	agent->RunSelf(5000);
	SoarHelper::init_check_to_find_refcount_leaks(agent);
}

void MiscTests::testMultipleKernels()
{
	sml::Kernel* kernel2 = sml::Kernel::CreateKernelInNewThread(0);
	assertTrue(kernel2 != NULL);
	assertTrue_msg(kernel2->GetLastErrorDescription(), !kernel2->HadError());

	sml::Agent* agent2 = kernel2->CreateAgent("soar2");
	assertTrue(agent2 != NULL);

	// Concurrent multi-Kernel stress test: exercise CreateKernelInNewThread (async SML)
	// alongside CreateKernelInCurrentThread(optimized=true) (DirectAddWME / DirectRun)
	// across two worker threads hammering shared Memory_Manager pools, Output_Manager,
	// EBC chunking, and SoarRand, plus a cross-kernel callback from kernel2 -> kernel3.
	sml::Kernel* kernel3 = sml::Kernel::CreateKernelInCurrentThread(true, 0);
	assertTrue(kernel3 != NULL);
	assertTrue_msg(kernel3->GetLastErrorDescription(), !kernel3->HadError());
	sml::Agent* agent3 = kernel3->CreateAgent("soar3");
	assertTrue(agent3 != NULL);

	const char* rules =
		"chunk always\n"
		"sp {propose*step (state <s> ^superstate nil ^io.input-link.tick <t>) --> "
		"(<s> ^operator <o1> + = ^operator <o2> + =) (<o1> ^name a ^t <t>) (<o2> ^name b ^t <t>)}\n"
		"sp {apply*step (state <s> ^operator <o>) (<o> ^t <t>) --> (<s> ^last-tick <t>)}\n";
	agent2->ExecuteCommandLine(rules);
	assertTrue(agent2->GetLastCommandLineResult());
	agent3->ExecuteCommandLine(rules);
	assertTrue(agent3->GetLastCommandLineResult());

	std::atomic<int> crossKernelCallbacks(0);
	std::atomic<bool> workerFailed(false);
	std::pair<sml::Agent*, std::atomic<int>*> cbCtx(agent3, &crossKernelCallbacks);
	int cbId = agent2->RegisterForRunEvent(
		sml::smlEVENT_AFTER_DECISION_CYCLE,
		[](sml::smlRunEventId, void* pUserData, sml::Agent*, sml::smlPhase)
		{
			auto* ctx = static_cast<std::pair<sml::Agent*, std::atomic<int>*>*>(pUserData);
			int prev = ctx->second->fetch_add(1);
			if (prev >= 0 && prev < 5)
			{
				std::string res = ctx->first->ExecuteCommandLine("print S1 -d 1");
				if (res.find("S1") == std::string::npos)
				{
					ctx->second->store(-1000);
				}
			}
		},
		&cbCtx);

	std::thread tA([&]() {
		for (int i = 0; i < 30; ++i)
		{
			sml::Identifier* il = agent2->GetInputLink();
			sml::WMElement* w = il->CreateIntWME("tick", i);
			agent2->Commit();
			agent2->RunSelf(2);
			std::string p = agent2->ExecuteCommandLine("print S1 -d 1");
			if (p.find("S1") == std::string::npos)
			{
				workerFailed.store(true);
			}
			w->DestroyWME();
			agent2->Commit();
		}
	});

	std::thread tB([&]() {
		for (int i = 0; i < 30; ++i)
		{
			sml::Identifier* il = agent3->GetInputLink();
			sml::WMElement* w = il->CreateIntWME("tick", i + 1000);
			agent3->Commit();
			kernel3->RunAllAgents(2); // exercises DirectRun when optimized=true
			std::string p = agent3->ExecuteCommandLine("print S1 -d 1");
			if (p.find("S1") == std::string::npos)
			{
				workerFailed.store(true);
			}
			w->DestroyWME();
			agent3->Commit();
		}
	});

	tA.join();
	tB.join();

	agent2->UnregisterForRunEvent(cbId);
	assertFalse_msg("Concurrent multi-Kernel worker failed", workerFailed.load());
	assertTrue_msg("Cross-kernel callback failed or did not fire", crossKernelCallbacks.load() >= 5);

	kernel3->Shutdown();
	delete kernel3;

	kernel2->Shutdown();
	delete kernel2;

	// Lock-free parallel multi-kernel / multi-agent test: 4 worker threads in one process,
	// each owning an independent Kernel with 3 unsynchronized Towers-of-Hanoi agents stepped
	// via staggered RunSelf slices, plus SMem/EpMem exercises, verifying exact completion.
	{
		const std::string tohPath = SoarHelper::GetResource("FunctionalTests_testTowersOfHanoiFast.soar");
		assertTrue_msg("Could not locate FunctionalTests_testTowersOfHanoiFast.soar", !tohPath.empty());
		std::ifstream tohFile(tohPath.c_str());
		std::string tohRules((std::istreambuf_iterator<char>(tohFile)), std::istreambuf_iterator<char>());
		assertTrue(!tohRules.empty());

		const int kNumThreads = 4;
		const int kAgentsPerThread = 3;
		std::atomic<int> solvedAgents(0);
		std::atomic<bool> parallelError(false);
		std::vector<std::thread> workers;

		for (int t = 0; t < kNumThreads; ++t)
		{
			workers.emplace_back([&, t]()
			{
				sml::Kernel* k = sml::Kernel::CreateKernelInCurrentThread(true, 0);
				if (!k || k->HadError())
				{
					parallelError.store(true);
					return;
				}
				std::vector<sml::Agent*> agents;
				for (int a = 0; a < kAgentsPerThread; ++a)
				{
					// Intentionally reuse identical agent names ("toh_0", ...) across kernels
					std::string name = "toh_" + std::to_string(a);
					sml::Agent* ag = k->CreateAgent(name.c_str());
					if (!ag)
					{
						parallelError.store(true);
						break;
					}
					ag->ExecuteCommandLine("watch 0");
					ag->ExecuteCommandLine(tohRules.c_str());
					if (!ag->GetLastCommandLineResult())
					{
						parallelError.store(true);
						break;
					}
					// Stagger initial decision slices so agents are never lockstep-synchronized
					ag->RunSelf(17 * (a + 1) + t);
					agents.push_back(ag);
				}

				for (sml::Agent* ag : agents)
				{
					ag->RunSelfForever();
					sml::ClientAnalyzedXML stats;
					ag->ExecuteCommandLineXML("stats", &stats);
					int dcs = stats.GetArgInt(sml::sml_Names::kParamStatsCycleCountDecision, -1);
					if (dcs == 2047)
					{
						solvedAgents.fetch_add(1);
					}
					else
					{
						parallelError.store(true);
					}
				}

				k->Shutdown();
				delete k;
			});
		}

		for (std::thread& th : workers)
		{
			th.join();
		}
		assertFalse_msg("Parallel in-process multi-kernel run encountered an error", parallelError.load());
		assertEquals(kNumThreads * kAgentsPerThread, solvedAgents.load());
	}

	agent->ExecuteCommandLine("p s1");
	assertTrue(agent->GetLastCommandLineResult());
}

void MiscTests::testSmemArithmetic()
{
	source("arithmetic.soar") ;
	agent->ExecuteCommandLine("watch 0");
	agent->ExecuteCommandLine("srand 1080");

	agent->RunSelfForever();

	sml::ClientAnalyzedXML stats;
	agent->ExecuteCommandLineXML("stats", &stats);
	assertTrue(stats.GetArgInt(sml::sml_Names::kParamStatsCycleCountDecision, -1) == 46436);
	SoarHelper::init_check_to_find_refcount_leaks(agent);
}


void MiscTests::testSource()
{
	source("big.soar");
	SoarHelper::init_check_to_find_refcount_leaks(agent);
}

void MiscTests::testSoarRand()
{
	int halftrials = 50000000;
	double accum = 0;
	for (int i = 0; i < halftrials * 2; ++i)
	{
		accum += SoarRand();
	}
	double off = (accum - halftrials) / halftrials;
	assertTrue(off < 0.001);
}

void MiscTests::testPreferenceDeallocation()
{
	source("testPreferenceDeallocation.soar");
    SoarHelper::check_learning_override(agent);
	agent->ExecuteCommandLine("run 10");

	sml::ClientAnalyzedXML response;
	agent->ExecuteCommandLineXML("stats", &response);
    // Local promoted o-support is no longer an external GDS ground. Removing
    // F1 ^bar therefore preserves S2 instead of forcing two rebuild decisions.
    assertEquals(4, response.GetArgInt(sml::sml_Names::kParamStatsCycleCountDecision, -1));
    std::string top = agent->ExecuteCommandLine("print S1 -d 3");
    assertTrue(top.find("^count 2") != std::string::npos);
    assertTrue(top.find("^bar bar") == std::string::npos);
    std::string substate = agent->ExecuteCommandLine("print S2 -d 1");
    assertTrue(substate.find("^hello world") != std::string::npos);
	SoarHelper::init_check_to_find_refcount_leaks(agent);
}

void MiscTests::testStopPhaseRetrieval()
{
    // The debugger relies on this particular XML command return value
	sml::ClientAnalyzedXML response;
	agent->ExecuteCommandLineXML("soar stop-phase", &response);
	assertTrue(response.GetArgInt(sml::sml_Names::kParamPhase, -1) == sml::smlPhase::sml_APPLY_PHASE);
}

void MiscTests::testProductionPrinting()
{
    // Tries to fully exercise Symbol::to_string
    agent->ExecuteCommandLine("sp {foo (state <s> ^superstate nil) --> (<s> ^one 1 ^two 2.0 ^three 3.0e0 ^foo bar ^|| hi ^|<bar>| bar ^|^baz| baz ^1 one ^|2.0| two)}");
    no_agent_assertTrue(agent->GetLastCommandLineResult());
    std::string spMessage = agent->ExecuteCommandLine("print foo");
    no_agent_assertTrue(spMessage == "sp {foo\n    (state <s> ^superstate nil)\n    -->\n    (<s> ^one 1 ^two 2.000000 ^three 3.000000 ^foo bar ^|| hi ^|<bar>| bar\n           ^|^baz| baz ^1 one ^|2.0| two)\n}\n\n");
}

void MiscTests::testLocationPredictionRhs()
{
	source("predict-location.soar");
    agent->RunSelf(1);
    std::string result = agent->ExecuteCommandLine("p s1");
    // Should contain "^new-x-position 17"
    no_agent_assertTrue_msg("extrapolate-x-position failed: " + result, result.find("^new-x-position 17") != std::string::npos);
    // Should contain ^new-y-position 10
    no_agent_assertTrue_msg("extrapolate-y-position failed: " + result, result.find("^new-y-position 10") != std::string::npos);
    // Should contain ^predicted-destination southeast-location
    no_agent_assertTrue_msg("select-point-closest-to-vector failed: " + result, result.find("^predicted-destination southeast-location") != std::string::npos);
}


void MiscTests::test529JustificationBug()
{
	std::string testName = "529-justification-bug";
	runTestSetup(testName);
	runTestExecute(testName, 11);

    SoarHelper::init_check_to_find_refcount_leaks(agent);
}

void MiscTests::test494Cd()
{
    agent->ExecuteCommandLine("cd");
}

//void MiscTests::testSoarDebugger()
//{
//	bool result = agent->SpawnDebugger();
//
//	assertTrue(result);
//
//#ifdef _MSC_VER
//	Sleep(10000);
//#else
//	sleep(10);
//#endif
//
//	agent->ExecuteCommandLine("run 10");
//
//	result = agent->KillDebugger();
//
//	assertTrue(result);
//}

void MiscTests::testPerceptReplayEscape()
{
	// Test percept replay with escaped spaces and regex patterns
	// Verifies GitHub issue fix where findDelimReplaceEscape function
	// was incorrectly removing backslashes from regex patterns
	
	// Test 1: Simple case
	{
		// Create file just before use
		std::ofstream testFile1("testPerceptReplayEscape_Simple.spr");
		testFile1 << "12345" << std::endl;
		testFile1 << "1 -1 add-wme I2 sensor reading string" << std::endl;
		testFile1 << "1 -2 add-wme I2 value 42 int" << std::endl;
		testFile1.close();
		
		// Load the file
		agent->ExecuteCommandLine("load percepts -o testPerceptReplayEscape_Simple.spr");
		
		// Delete file immediately after loading
		std::remove("testPerceptReplayEscape_Simple.spr");
		
		agent->Commit();
		agent->RunSelf(2);
		
		// Synchronize input link so SML can see the loaded percepts
		agent->SynchronizeInputLink();
		
		// Check input link WMEs directly via SML
		sml::Identifier* pInputLink = agent->GetInputLink();
		
		sml::WMElement* pSensor = pInputLink->FindByAttribute("sensor", 0);
		sml::WMElement* pValue = pInputLink->FindByAttribute("value", 0);
		assertTrue_msg("Should find sensor WME", pSensor != nullptr);
		assertTrue_msg("Should find value WME", pValue != nullptr);
		if (pSensor && pValue) {
			assertTrue_msg("Sensor value should be 'reading'", std::string(pSensor->GetValueAsString()) == "reading");
			assertTrue_msg("Value should be 42", std::string(pValue->GetValueAsString()) == "42");
		}
		
		agent->ExecuteCommandLine("load percepts --close", false, false);
		tearDown(false);
		setUp();
	}
	
	// Test 2: Escaped spaces
	{
		// Create file just before use
		std::ofstream testFile2("testPerceptReplayEscape_Escaped.spr");
		testFile2 << "67890" << std::endl;
		testFile2 << "1 -1 add-wme I2 name\\ with\\ spaces test-value string" << std::endl;
		testFile2 << "1 -2 add-wme I2 status active string" << std::endl;
		testFile2.close();
		
		// Load the file
		agent->ExecuteCommandLine("load percepts --open testPerceptReplayEscape_Escaped.spr");
		
		// Delete file immediately after loading
		std::remove("testPerceptReplayEscape_Escaped.spr");
		
		agent->RunSelf(2, sml::sml_DECIDE);
		agent->Commit();
		
		// Synchronize input link so SML can see the loaded percepts
		agent->SynchronizeInputLink();
		
		// Check that escaped spaces were converted to regular spaces
		sml::Identifier* pInputLink2 = agent->GetInputLink();
		sml::WMElement* pNameSpaces = pInputLink2->FindByAttribute("name with spaces", 0);
		sml::WMElement* pStatus = pInputLink2->FindByAttribute("status", 0);
		assertTrue_msg("Should find 'name with spaces' WME (escaped spaces converted)", pNameSpaces != nullptr);
		assertTrue_msg("Should find status WME", pStatus != nullptr);
		if (pNameSpaces && pStatus) {
			assertTrue_msg("Name with spaces value should be 'test-value'", std::string(pNameSpaces->GetValueAsString()) == "test-value");
			assertTrue_msg("Status should be 'active'", std::string(pStatus->GetValueAsString()) == "active");
		}
		
		agent->ExecuteCommandLine("load percepts --close", false, false);
		tearDown(false);
		setUp();
	}
	
	// Test 3: Regex patterns with backslashes
	{
		// Create file just before use
		std::ofstream testFile3("testPerceptReplayEscape_Regex.spr");
		testFile3 << "11111" << std::endl;
		testFile3 << "1 -1 add-wme I2 pattern \\d+\\w+ string" << std::endl;
		testFile3 << "1 -2 add-wme I2 regex-test \\s*\\w+ string" << std::endl;
		testFile3.close();
		
		// Load the file
		agent->ExecuteCommandLine("load percepts --open testPerceptReplayEscape_Regex.spr");
		
		// Delete file immediately after loading
		std::remove("testPerceptReplayEscape_Regex.spr");
		
		agent->RunSelf(2, sml::sml_DECIDE);
		agent->Commit();
		
		// Synchronize input link so SML can see the loaded percepts
		agent->SynchronizeInputLink();
		
		// Check that regex patterns with backslashes were preserved
		sml::Identifier* pInputLink3 = agent->GetInputLink();
		sml::WMElement* pPattern = pInputLink3->FindByAttribute("pattern", 0);
		sml::WMElement* pRegexTest = pInputLink3->FindByAttribute("regex-test", 0);
		assertTrue_msg("Should find pattern WME", pPattern != nullptr);
		assertTrue_msg("Should find regex-test WME", pRegexTest != nullptr);
		if (pPattern && pRegexTest) {
			std::string patternValue = pPattern->GetValueAsString();
			std::string regexValue = pRegexTest->GetValueAsString();
			// Regex patterns should preserve backslashes
			assertTrue_msg("Pattern should contain backslashes", patternValue.find("\\") != std::string::npos);
			assertTrue_msg("Regex-test should contain backslashes", regexValue.find("\\") != std::string::npos);
			// Specifically check for the regex patterns (they should contain d+ and s*)
			assertTrue_msg("Pattern should contain 'd+'", patternValue.find("d+") != std::string::npos);
			assertTrue_msg("Regex-test should contain 's*'", regexValue.find("s*") != std::string::npos);
		}
		
		agent->ExecuteCommandLine("load percepts --close", false, false);
	}
	
	SoarHelper::init_check_to_find_refcount_leaks(agent);
}

void MiscTests::testGDSCloneSupport()
{
    for (const char* mode : {"never", "always"})
    {
        tearDown(false);
        setUp();
        agent->ExecuteCommandLine("excise --all");
        source("gds-clone-support.soar");
        agent->ExecuteCommandLine((std::string("chunk ") + mode).c_str());
        agent->ExecuteCommandLine("smem --add { (<c> ^handle sample ^item-type predicate ^argnum 1 ^primary-rtype single ^predicate-structure <p>) (<p> ^feature value) }");
        sml::Identifier* query = agent->GetInputLink()->CreateIdWME("concept-query");
        query->CreateStringWME("name", "sample");
        query->CreateStringWME("type", "unary");
        agent->Commit();
        agent->RunSelf(40);
        std::string wm;
        for (const std::string& goal : SoarHelper::getGoalStack(agent))
        {
            wm += agent->ExecuteCommandLine(("print " + goal + " -d 20").c_str());
        }
        for (const char* token : {"^formated predicate", "^handle sample", "^feature value", "^gtype predicate"})
        {
            assertTrue_msg(std::string(mode) + ": retrieval missing " + token, wm.find(token) != std::string::npos);
        }
    }
}

void MiscTests::testGDSIndependentDependencies()
{
    for (const char* mode : {"never", "always"})
    {
        // 18 order/withdrawal controls and 4 shared-result controls.
        for (int order = 0; order < 4; ++order)
        {
            for (int change = 0; change < (order == 3 ? 2 : 3); ++change)
            {
                tearDown(false);
                setUp();
                agent->ExecuteCommandLine("excise --all");
                agent->ExecuteCommandLine((std::string("chunk ") + mode).c_str());
                source(order == 3 ? "gds-shared-support.soar" : "gds-independent-dependencies.soar");
                sml::Identifier* il = agent->GetInputLink();
                sml::StringElement* a = il->CreateStringWME("a", order == 2 ? "no" : "yes");
                sml::StringElement* b = il->CreateStringWME("b", order == 1 ? "no" : "yes");
                il->CreateStringWME("local-gate", "yes");
                agent->Commit();
                agent->RunSelf(3);
                if (order == 1 || order == 2)
                {
                    (order == 1 ? b : a)->Update("yes");
                    agent->Commit();
                    agent->RunSelf(4);
                }
                std::string wm = agent->ExecuteCommandLine("print S2 -d 1");
                if (order == 3)
                {
                    assertTrue(wm.find("^shared yes") != std::string::npos);
                }
                else
                {
                    for (const char* attr : {"^branch-a yes", "^chain-a yes", "^branch-b yes", "^chain-b yes"})
                    {
                        assertTrue_msg(attr, wm.find(attr) != std::string::npos);
                    }
                }
                std::string gds = agent->ExecuteCommandLine("print --gds");
                assertTrue(gds.find("^a yes") != std::string::npos);
                assertTrue(gds.find("^b yes") != std::string::npos);
                if (change < 2)
                {
                    (change == 0 ? a : b)->Update("no");
                }
                else
                {
                    il->CreateStringWME("unrelated", "new");
                }
                agent->Commit();
                agent->RunSelf(1);
                std::string stack = agent->ExecuteCommandLine("print --stack");
                assertTrue_msg(std::string(mode) + ": wrong retraction for order " + std::to_string(order) + ", change " + std::to_string(change),
                    (stack.find("==>S: S2 ") == std::string::npos) == (change < 2));
            }
        }
    }
}

void MiscTests::testGDSPromotedSupport()
{
    for (const char* mode : {"never", "always"})
    {
        tearDown(false);
        setUp();
        agent->ExecuteCommandLine("excise --all");
        agent->ExecuteCommandLine((std::string("chunk ") + mode).c_str());
        source("gds-promoted-o-support.soar");
        sml::StringElement* external = agent->GetInputLink()->CreateStringWME("external", "yes");
        agent->Commit();
        bool cleaned = false;
        for (int i = 0; i < 18 && !cleaned; ++i)
        {
            agent->RunSelf(1);
            std::string wm = agent->ExecuteCommandLine("print S2 -d 2");
            cleaned = wm.find("^cleaned yes") != std::string::npos;
        }
        assertTrue_msg(std::string(mode) + ": local effect cleanup removed S2", cleaned);
        external->Update("no");
        agent->Commit();
        agent->RunSelf(1);
        std::string stack = agent->ExecuteCommandLine("print --stack");
        assertTrue(stack.find("==>S: S2 ") == std::string::npos);

        tearDown(false);
        setUp();
        agent->ExecuteCommandLine("excise --all");
        agent->ExecuteCommandLine((std::string("chunk ") + mode).c_str());
        source("gds-promoted-i-support.soar");
        sml::StringElement* premise = agent->GetInputLink()->CreateStringWME("a", "yes");
        agent->GetInputLink()->CreateStringWME("b", "yes");
        agent->Commit();
        agent->RunSelf(4);
        std::string wm = agent->ExecuteCommandLine("print S2 -d 3");
        assertTrue(wm.find("^answer yes") != std::string::npos);
        premise->Update("no");
        agent->Commit();
        agent->RunSelf(1);
        stack = agent->ExecuteCommandLine("print --stack");
        assertTrue(stack.find("==>S: S2 ") == std::string::npos);
    }

    // #593: Removed WME held in an older co-existing acceptable preference's instantiation must not
    //       keep a stale w->gds pointer across MP_gds pool reuse or be added to a GDS by elaborate_gds,
    //       and removing a subgoal with an empty GDS must not leak its MP_gds block.
    {
        tearDown(false);
        setUp();
        // Regression test for #593: a WME removed from WM (freeing its subgoal GDS back to MP_gds,
        // which a new subgoal GDS then reuses) can remain alive via an unevaluated o-support
        // instantiation on a pre-existing WME.  When an i-supported preference later takes the head
        // of that slot and a new o-supported rule backtraces through all slot preferences, elaborate_gds
        // must skip the removed WME rather than unlinking its stale gds pointer from the reused GDS
        // or splicing the removed WME onto the superstate GDS.
        agent->ExecuteCommandLine("excise --all");
        agent->ExecuteCommandLine("init-soar");
        agent->ExecuteCommandLine("chunk never");

        const char* gds593Rules[] = {
            "sp {s2*base-bridge (state <s> ^superstate <s1>) (<s1> ^superstate nil -^io.input-link.drop-bridge yes) --> (<s> ^bridge yes +)}",
            "sp {s2*p-init (state <s> ^superstate <s1> -^temp -^sub1-done) (<s1> ^superstate nil) --> (<s> ^operator <o> + >) (<o> ^name init-temp)}",
            "sp {s2*a-init (state <s> ^operator.name init-temp) --> (<s> ^temp yes)}",
            "sp {s2*p-sub1 (state <s> ^superstate.superstate nil ^temp yes -^sub1-done) --> (<s> ^operator <o> +) (<o> ^name op-sub1)}",
            "sp {s3*p-mark (state <s> ^superstate.operator.name op-sub1 -^marked) --> (<s> ^operator <o> + >) (<o> ^name mark)}",
            "sp {s3*a-mark (state <s> ^operator.name mark ^superstate.temp yes) --> (<s> ^marked yes)}",
            "sp {s3*p-ret (state <s> ^superstate.operator.name op-sub1 ^marked yes) --> (<s> ^operator <o> +) (<o> ^name ret)}",
            "sp {s3*a-ret :o-support (state <s> ^operator.name ret ^superstate <s2>) --> (<s2> ^sub1-done yes)}",
            "sp {s2*p-bridge (state <s> ^superstate.superstate nil ^sub1-done yes -^bridged) --> (<s> ^operator <o> + >) (<o> ^name make-bridge)}",
            "sp {s2*a-bridge (state <s> ^operator.name make-bridge ^temp yes) --> (<s> ^bridge yes)}",
            "sp {s2*a-bridged (state <s> ^operator.name make-bridge) --> (<s> ^bridged yes)}",
            "sp {s2*p-drop (state <s> ^superstate.superstate nil ^bridged yes ^temp yes) --> (<s> ^operator <o> + >) (<o> ^name drop-temp)}",
            "sp {s2*a-drop (state <s> ^operator.name drop-temp ^temp yes) --> (<s> ^temp yes -)}",
            "sp {s2*p-sub2 (state <s> ^superstate.superstate nil ^bridged yes -^temp) --> (<s> ^operator <o> +) (<o> ^name op-sub2)}",
            "sp {s3*p-hold (state <s> ^superstate.operator.name op-sub2 -^hold) --> (<s> ^operator <o> + >) (<o> ^name hold)}",
            "sp {s3*a-hold (state <s> ^operator.name hold ^superstate.superstate.io.input-link.live yes) --> (<s> ^hold yes)}",
            "sp {s2*isup-bridge :i-support (state <s> ^superstate <s1> ^operator.name op-sub2) (<s1> ^superstate nil ^io.input-link <il>) (<il> ^arm yes -^drop-bridge yes) --> (<s> ^bridge yes + ^ready yes)}",
            "sp {s2*trig :o-support (state <s> ^superstate.superstate nil ^ready yes ^bridge yes -^triggered) --> (<s> ^triggered yes)}",
            "sp {s2*drop-bridge :o-support (state <s> ^superstate <s1> ^bridge yes) (<s1> ^superstate nil ^io.input-link.drop-bridge yes) --> (<s> ^bridge yes -)}",
        };
        for (const char* rule : gds593Rules)
        {
            agent->ExecuteCommandLine(rule);
            assertTrue_msg(std::string("#593 failed sourcing rule: ") + rule, agent->GetLastCommandLineResult());
        }

        sml::Identifier* il = agent->GetInputLink();
        sml::StringElement* w_live = il->CreateStringWME("live", "yes");
        sml::StringElement* w_arm = il->CreateStringWME("arm", "no");
        sml::StringElement* w_drop_bridge = il->CreateStringWME("drop-bridge", "no");
        agent->Commit();

        agent->RunSelf(12);
        w_arm->Update("yes");
        agent->Commit();
        agent->RunSelf(2);

        std::string gds_after = agent->ExecuteCommandLine("print --gds");
        assertTrue_msg("#593 stale removed WME wiped ^live yes from active subgoal GDS: " + gds_after,
                       gds_after.find("^live yes") != std::string::npos);
        assertTrue_msg("#593 removed WME ^temp yes was spliced onto GDS: " + gds_after,
                       gds_after.find("^temp yes") == std::string::npos);

        // Now reject ^bridge yes so s2*a-bridge's preference leaves TM and deallocates W_temp to MP_wme;
        // churn MP_wme and verify neither S2's GDS nor S4's GDS holds a dangling WME or freed GDS pointer.
        w_drop_bridge->Update("yes");
        sml::StringElement* w_churn1 = il->CreateStringWME("churn1", "a");
        sml::StringElement* w_churn2 = il->CreateStringWME("churn2", "b");
        agent->Commit();
        agent->RunSelf(2);

        std::string gds_after_dealloc = agent->ExecuteCommandLine("print --gds");
        assertTrue_msg("#593 GDS corrupted after support instantiation deallocation: " + gds_after_dealloc,
                       gds_after_dealloc.find("^live yes") != std::string::npos &&
                       gds_after_dealloc.find("^temp yes") == std::string::npos);

        // Changing ^live must cleanly retract the op-sub2 substate (S4) via its intact GDS.
        std::string s4_check_before = agent->ExecuteCommandLine("print S4");
        assertTrue_msg("#593 expected S4 substate with ^hold yes before ^live update: " + s4_check_before,
                       s4_check_before.find("^hold yes") != std::string::npos);

        w_live->Update("no");
        agent->Commit();
        agent->RunSelf(1);
        std::string stack_after = agent->ExecuteCommandLine("print --stack");
        assertTrue_msg("#593 S4 failed to retract when ^live changed: " + stack_after,
                       stack_after.find("S4") == std::string::npos);

        w_churn1->DestroyWME();
        w_churn2->DestroyWME();
        w_drop_bridge->DestroyWME();
        w_arm->DestroyWME();
        w_live->DestroyWME();
        agent->Commit();
    }
}

void MiscTests::testReteAndSupportDefects()
{
    // #6: Cross-type relational comparisons fail antisymmetrically; 64-bit integer comparisons do not overflow
    agent->ExecuteCommandLine("excise --all");
    agent->ExecuteCommandLine("sp {init (state <s> ^superstate nil) --> (<s> ^str foo ^num 5 ^big 9223372036854775807 ^neg -2)}");
    agent->ExecuteCommandLine("sp {bad-lt1 (state <s> ^str { < 5 }) --> (<s> ^cross-lt1 yes)}");
    agent->ExecuteCommandLine("sp {bad-lt2 (state <s> ^num { < foo }) --> (<s> ^cross-lt2 yes)}");
    agent->ExecuteCommandLine("sp {bad-gt (state <s> ^str <x> ^num { > <x> }) --> (<s> ^cross-gt yes)}");
    agent->ExecuteCommandLine("sp {no-overflow (state <s> ^big <b1> ^neg { < <b1> }) --> (<s> ^overflow-fixed yes)}");
    agent->ExecuteCommandLine("sp {overflow-bad (state <s> ^big { < -2 }) --> (<s> ^overflow-bug yes)}");
    agent->RunSelf(1);
    std::string wm = agent->ExecuteCommandLine("print S1 -d 1");
    assertTrue_msg("#6 cross-lt1 matched", wm.find("^cross-lt1") == std::string::npos);
    assertTrue_msg("#6 cross-lt2 matched", wm.find("^cross-lt2") == std::string::npos);
    assertTrue_msg("#6 cross-gt matched", wm.find("^cross-gt") == std::string::npos);
    assertTrue_msg("#6 overflow-fixed missing", wm.find("^overflow-fixed yes") != std::string::npos);
    assertTrue_msg("#6 overflow-bug matched", wm.find("^overflow-bug") == std::string::npos);

    // #10: Mixed operator elaboration + application gets i-support even when warnings are disabled;
    //      operator elaboration in a substate stays i-supported when matched across nested states
    tearDown(false);
    setUp();
    agent->ExecuteCommandLine("excise --all");
    agent->ExecuteCommandLine("output warnings --disable");
    agent->ExecuteCommandLine("sp {propose-go (state <s> ^superstate nil) --> (<s> ^operator <o> +) (<o> ^name go)}");
    agent->ExecuteCommandLine("sp {mixed-rule (state <s> ^operator <o>) (<o> ^name go) --> (<o> ^elab 1) (<s> ^mixed-flag yes)}");
    agent->RunSelf(2);
    std::string prefs = agent->ExecuteCommandLine("preferences S1 mixed-flag --names");
    assertTrue_msg("#10 mixed rule got o-support with warnings off: " + prefs, prefs.find(":I") != std::string::npos);

    // #11: User RL rules differing only in numeric preference value are not rejected as duplicates;
    //      rules differing after a leading funcall or in funcall arg count are not rejected
    tearDown(false);
    setUp();
    agent->ExecuteCommandLine("excise --all");
    agent->ExecuteCommandLine("sp {rl-a (state <s> ^superstate nil ^operator <o> +) --> (<s> ^operator <o> = 1.0)}");
    std::string res_rl = agent->ExecuteCommandLine("sp {rl-b (state <s> ^superstate nil ^operator <o> +) --> (<s> ^operator <o> = 2.0)}");
    assertTrue_msg("#11 second RL rule rejected as duplicate", res_rl.find("Ignoring") == std::string::npos);
    agent->ExecuteCommandLine("sp {fn-a (state <s> ^superstate nil) --> (write |hi|) (<s> ^a 1)}");
    std::string res_fn = agent->ExecuteCommandLine("sp {fn-b (state <s> ^superstate nil) --> (write |hi|) (<s> ^b 2)}");
    assertTrue_msg("#11 rule after funcall rejected as duplicate", res_fn.find("Ignoring") == std::string::npos);
    agent->ExecuteCommandLine("sp {plus-2 (state <s> ^superstate nil) --> (<s> ^val (+ 1 2))}");
    std::string res_plus = agent->ExecuteCommandLine("sp {plus-3 (state <s> ^superstate nil) --> (<s> ^val (+ 1 2 3))}");
    assertTrue_msg("#11 funcall with extra arg rejected as duplicate", res_plus.find("Ignoring") == std::string::npos);
}

void MiscTests::testRHSMathAndSymbolDefects()
{
    // #12, #13, #21: sum/product with floats, set_reduce error string without bars,
    // select-point-closest-to-vector across multiple slots/empty set + loud failure on malformed point, and canonical +0.0
    agent->ExecuteCommandLine("excise --all");
    agent->ExecuteCommandLine("sp {init (state <s> ^superstate nil) --> "
                              "(<s> ^nums <n> ^pts <p> ^empty-pts <ep> ^bad-pts <bp> ^neg-zero (* -1.0 0.0)) "
                              "(<n> ^a 0.5 ^b 2 ^c 1.5) "
                              "(<p> ^pt1 <p1> ^pt2 <p2>) "
                              "(<p1> ^x 10 ^y 0 ^id east) "
                              "(<p2> ^x 0 ^y 10 ^id north) "
                              "(<bp> ^incomplete <p3>) "
                              "(<p3> ^x 1)}");
    agent->ExecuteCommandLine("sp {compute (state <s> ^superstate nil ^nums <n> ^pts <p> ^empty-pts <ep>) --> "
                              "(<s> ^total (sum <n>) ^prod (product <n>) "
                              "^bad-set (set-count 123) "
                              "^empty-closest (select-point-closest-to-vector 0 0 90 <ep>) "
                              "^closest (select-point-closest-to-vector 0 0 90 <p>))}");
    agent->ExecuteCommandLine("sp {compute-malformed (state <s> ^superstate nil ^bad-pts <bp>) --> "
                              "(<s> ^malformed-closest (select-point-closest-to-vector 0 0 90 <bp>))}");
    agent->RunSelf(1);
    std::string wm = agent->ExecuteCommandLine("print S1 -d 1");
    assertTrue_msg("#12 sum float failed: " + wm, wm.find("^total 4.") != std::string::npos);
    assertTrue_msg("#12 product float failed: " + wm, wm.find("^prod 1.5") != std::string::npos);
    assertTrue_msg("#13 set-count error has escaped bars: " + wm, wm.find("^bad-set |ERROR: First parameter needs to be an identifier.|") != std::string::npos);
    assertTrue_msg("#13 select-point failed: " + wm, wm.find("^closest east") != std::string::npos);
    assertTrue_msg("#24 empty select-point failed: " + wm, wm.find("^empty-closest no_valid_point") != std::string::npos);
    assertTrue_msg("#24 malformed select-point did not fail loudly: " + wm, wm.find("^malformed-closest") == std::string::npos);
    assertTrue_msg("#21 negative zero not folded: " + wm, wm.find("-0.0") == std::string::npos);
}

void MiscTests::testIdentifierAttrAndEBCDefects()
{
    // #30: Identifier used only as an attribute is kept while linked and GC'd when unlinked,
    //      and multiple identifier-valued attributes sharing a value do not crash EpMem or SMem (HACK 1A)
    agent->ExecuteCommandLine("excise --all");
    agent->ExecuteCommandLine("smem --enable");
    agent->ExecuteCommandLine("epmem --set learning on");
    agent->ExecuteCommandLine("epmem --set trigger dc");
    agent->ExecuteCommandLine("sp {propose-make (state <s> ^superstate nil -^step) --> (<s> ^operator <o> +) (<o> ^name make)}");
    agent->ExecuteCommandLine("sp {apply-make (state <s> ^operator.name make ^smem.command <sc>) --> "
                              "(<s> ^<x> <shared> ^<y> <shared> ^<z> yes ^<w> yes ^holder <box> ^step 1) "
                              "(<box> ^<x> <shared> ^<y> <shared> ^kind job) "
                              "(<x> ^tag alive) (<y> ^tag alive2) (<shared> ^kind job) (<sc> ^store <box>)}");
    agent->ExecuteCommandLine("sp {read-attr-id (state <s> ^<x> <shared>) (<x> ^tag alive) --> (<s> ^saw-attr-id yes)}");
    agent->RunSelf(3);
    std::string wm = agent->ExecuteCommandLine("print S1 -d 2");
    assertTrue_msg("#30 identifier attribute not reachable: " + wm, wm.find("^saw-attr-id yes") != std::string::npos);

    // #5 & #8: State no-change substate returning a deep-copied structure promotes it and names the chunk *snc* (rule-based naming)
    tearDown(false);
    setUp();
    agent->ExecuteCommandLine("excise --all");
    agent->ExecuteCommandLine("chunk always");
    agent->ExecuteCommandLine("chunk naming-style rule");
    agent->ExecuteCommandLine("sp {init (state <s> ^superstate nil) --> (<s> ^src <x>) (<x> ^v 42)}");
    agent->ExecuteCommandLine("sp {sub-propose (state <s> ^superstate <ss> ^impasse no-change ^attribute state) (<ss> ^superstate nil ^src <x>) --> (<s> ^operator <o> +) (<o> ^name copy-it ^src <x>)}");
    agent->ExecuteCommandLine("sp {sub-apply (state <s> ^superstate <ss> ^operator <o> ^impasse no-change ^attribute state) (<o> ^name copy-it ^src <x>) --> (<ss> ^copied (deep-copy <x>))}");
    agent->RunSelf(3);
    std::string chunks = agent->ExecuteCommandLine("print -cf");
    assertTrue_msg("#5 StateNoChange naming missing: " + chunks, chunks.find("*StateNoChange*") != std::string::npos);
    assertTrue_msg("#8 deep-copy child not in chunk: " + chunks, chunks.find("^v 42") != std::string::npos);

    // RHS function STI birth level invariant: empty (deep-copy <empty>) in attr/value positions and nested
    // (from-st-xml ...) inside a substate construct all STIs at the enclosing goal level (>= TOP_GOAL_LEVEL)
    // rather than NO_WME_LEVEL (0), so substate-local XML children are not misclassified as top-state grounds.
    tearDown(false);
    setUp();
    agent->ExecuteCommandLine("excise --all");
    agent->ExecuteCommandLine("chunk always");
    agent->ExecuteCommandLine(
        "sp {top*init (state <s> ^superstate nil) --> (<s> ^empty <e>)}\n"
        "sp {sub*propose (state <s> ^superstate <ss> ^impasse no-change ^attribute state -^xml-root) (<ss> ^empty <e>) --> "
        "(<s> ^operator <o> +) (<o> ^name build-rhs ^empty <e>)}\n"
        "sp {sub*apply (state <s> ^operator <o>) (<o> ^name build-rhs ^empty <e>) --> "
        "(<s> ^(deep-copy <e>) (deep-copy <e>) ^xml-root (from-st-xml |<pkg><inner><leaf>ok</leaf></inner></pkg>|))}\n"
        "sp {sub*finish (state <s> ^xml-root.inner.leaf <val> ^<dyn-attr> <dyn-val> ^superstate <ss>) --> (<ss> ^rhs-level-ok <val>)}");
    agent->RunSelf(5);
    std::string rhsLevelS1 = agent->ExecuteCommandLine("print S1 -d 1");
    assertTrue_msg("RHS function STI birth level failed for empty deep-copy / nested from-st-xml: " + rhsLevelS1,
                   rhsLevelS1.find("^rhs-level-ok ok") != std::string::npos);
    SoarHelper::init_check_to_find_refcount_leaks(agent);

    // #20: Top-level OSK preference on a substate returned as a result learns a justification, not a literal-ID chunk
    tearDown(false);
    setUp();
    agent->ExecuteCommandLine("excise --all");
    agent->ExecuteCommandLine("chunk always");
    agent->ExecuteCommandLine("sp {return-sub (state <s> ^superstate <ss>) (<ss> ^superstate nil -^sub) --> (<ss> ^sub <s>)}");
    agent->ExecuteCommandLine("sp {sub-propose (state <s> ^superstate <ss>) (<ss> ^superstate nil) --> (<s> ^operator <o1> + <o2> +) (<o1> ^name a) (<o2> ^name b)}");
    agent->ExecuteCommandLine("sp {top-prefer (state <s> ^superstate nil ^sub <sub-s>) (<sub-s> ^operator <o1> + ^operator <o2> +) (<o1> ^name a) (<o2> ^name b) --> (<sub-s> ^operator <o1> > <o2>)}");
    agent->ExecuteCommandLine("sp {sub-apply (state <s> ^superstate <ss> ^operator.name a) --> (<ss> ^done yes)}");
    agent->RunSelf(4);
    std::string learned = agent->ExecuteCommandLine("print -c");
    assertTrue_msg("#20 learned chunk from top-level OSK: " + learned, learned.find("chunk*sub-apply") == std::string::npos);

    // $ (CONSTANT_MATCH_TEST) Bug 1: $ inside negated conditions (NCC and single negation, chunk never & chunk always)
    tearDown(false);
    setUp();
    agent->ExecuteCommandLine("excise --all");
    agent->ExecuteCommandLine("chunk always");
    agent->ExecuteCommandLine(
        "sp {propose*initialize (state <s> ^superstate nil -^name) --> (<s> ^operator <o> + >) (<o> ^name initialize)}\n"
        "sp {apply*initialize (state <s> ^operator.name initialize) --> "
        "(<s> ^name test ^objects <os> ^target <t>) (<os> ^object <a> <b>) (<a> ^handle A) (<b> ^handle B) (<t> ^handle C)}\n"
        "sp {propose*pick (state <s> ^name test ^objects.object.handle <h>) --> (<s> ^operator <o> +) (<o> ^name pick ^handle <h>)}\n"
        "sp {result*ncc-dollar (state <ss> ^superstate <s>) (<s> ^target.handle <h>) -{(<s> ^objects.object <ob>) (<ob> ^handle $ <h>)} --> (<s> ^target-is-new true)}\n"
        "sp {result*neg-dollar (state <ss> ^superstate <s>) (<s> ^target.handle $ <h> -^direct-hit $ <h>) --> (<s> ^target-unchecked true)}\n"
        "sp {halt*done (state <s> ^name test ^target-is-new true ^target-unchecked true) --> (halt)}");
    assertTrue_msg("Failed to source negated-dollar rules", agent->GetLastCommandLineResult());
    std::string negDollarPrint;
    int negCbId = agent->RegisterForPrintEvent(
        sml::smlEVENT_PRINT,
        [](sml::smlPrintEventId, void* pUserData, sml::Agent*, char const* pMsg)
        {
            if (pMsg) static_cast<std::string*>(pUserData)->append(pMsg);
        },
        &negDollarPrint);
    agent->RunSelf(10);
    agent->UnregisterForPrintEvent(negCbId);
    assertTrue_msg("Negated $ triggered fatal hash_test error: " + negDollarPrint,
                   negDollarPrint.find("bad test type in hash_test") == std::string::npos);
    std::string s1NegDollar = agent->ExecuteCommandLine("print S1 -d 2");
    assertTrue_msg("Negated $ rule did not produce ^target-is-new true: " + s1NegDollar,
                   s1NegDollar.find("^target-is-new true") != std::string::npos &&
                   s1NegDollar.find("^target-unchecked true") != std::string::npos);
    std::string nccChunk = agent->ExecuteCommandLine("print --full");
    assertTrue_msg("Chunk from negated-only $ did not literalize C cleanly: " + nccChunk,
                   nccChunk.find("^handle C)") != std::string::npos &&
                   nccChunk.find("chunk*result*ncc-dollar") != std::string::npos);

    // $ (CONSTANT_MATCH_TEST) Bug 2: $ after another test inside { ... } ({ <> <ha> $ <hb> }) loads and chunks cleanly
    tearDown(false);
    setUp();
    agent->ExecuteCommandLine("excise --all");
    agent->ExecuteCommandLine("chunk always");
    agent->ExecuteCommandLine(
        "sp {propose*initialize (state <s> ^superstate nil -^name) --> (<s> ^operator <o> + >) (<o> ^name initialize)}\n"
        "sp {apply*initialize (state <s> ^operator.name initialize) --> "
        "(<s> ^name test ^objects <os>) (<os> ^object <a> <b>) (<a> ^handle A) (<b> ^handle B)}\n"
        "sp {propose*pick (state <s> ^name test ^objects.object.handle <h>) --> (<s> ^operator <o> +) (<o> ^name pick ^handle <h>)}\n"
        "sp {result*conjunctive-relational-dollar (state <ss> ^superstate <s>) (<s> ^objects <os>) (<os> ^object <a> <b>) "
        "(<a> ^handle <ha>) (<b> ^handle { <> <ha> $ <hb> }) --> (<s> ^pair <p>) (<p> ^first <ha> ^second <hb>)}\n"
        "sp {halt*done (state <s> ^name test ^pair) --> (halt)}");
    assertTrue_msg("Failed to source { <> <ha> $ <hb> } rule", agent->GetLastCommandLineResult());
    agent->RunSelf(10);
    std::string conjDollarChunks = agent->ExecuteCommandLine("print --full");
    assertTrue_msg("{ <> <ha> $ <hb> } chunk missing literalized inequality: " + conjDollarChunks,
                   conjDollarChunks.find("chunk*result*conjunctive-relational-dollar") != std::string::npos &&
                   conjDollarChunks.find("<> B") != std::string::npos &&
                   conjDollarChunks.find("^second B") != std::string::npos);

    // Conjunctive test deletion pass-by-reference (variablize_tests_by_lookup / update_identities_in_tests_by_lookup)
    // and SAME_TYPE_TEST (<=>) preservation across chunking, quiescence justifications, and `chunk never`
    for (const char* mode : {"always", "never"})
    {
        tearDown(false);
        setUp();
        agent->ExecuteCommandLine("excise --all");
        agent->ExecuteCommandLine((std::string("chunk ") + mode).c_str());
        agent->ExecuteCommandLine(
            "sp {init*propose (state <s> ^superstate nil -^box) --> (<s> ^operator <o> +) (<o> ^name init)}\n"
            "sp {init*apply (state <s> ^operator.name init) --> (<s> ^box <b1>) (<b1> ^val 42)}\n"
            "sp {op1 (state <s> ^superstate nil ^box <b1> -^picked) --> (<s> ^operator <o1> +) (<o1> ^name op1)}\n"
            "sp {op2 (state <s> ^superstate nil ^box <b1> -^picked) --> (<s> ^operator <o2> +) (<o2> ^name op2)}\n"
            "sp {apply*op1 (state <s> ^operator.name op1) --> (<s> ^picked op1)}\n"
            "sp {sub*local (state <s> ^impasse tie) --> (<s> ^scratch <loc>)}\n"
            "sp {sub*ret (state <s> ^impasse tie ^superstate <ss> ^scratch <loc>) "
            "(<ss> ^box <b1> ^operator <o> +) (<b1> ^val <v>) (<o> ^name op1) -(<b1> ^val { <v> <=> <loc> }) --> "
            "(<ss> ^operator <o> >)}");
        assertTrue_msg("Failed to source <=>/ungrounded-STI tie rules", agent->GetLastCommandLineResult());
        agent->RunSelf(5);
        std::string s1Picked = agent->ExecuteCommandLine("print S1 -d 1");
        assertTrue_msg(std::string("mode=") + mode + " failed to resolve tie via <=>/ungrounded-STI rule: " + s1Picked,
                       s1Picked.find("^picked op1") != std::string::npos);
    }

    // Quiescence-reverted justification with ungrounded STI SAME_TYPE_TEST + grounded superstate SAME_TYPE_TEST under `chunk never`
    tearDown(false);
    setUp();
    agent->ExecuteCommandLine("excise --all");
    agent->ExecuteCommandLine("chunk always");
    agent->ExecuteCommandLine(
        "sp {elab (state <s> ^superstate nil) --> (<s> ^box <b1>) (<b1> ^val 42)}\n"
        "sp {sub*local (state <s> ^impasse no-change ^attribute state) --> (<s> ^scratch <loc>)}\n"
        "sp {sub*ret (state <s> ^impasse no-change ^attribute state ^quiescence t ^superstate <ss> ^scratch <loc>) "
        "(<ss> ^box <b1>) (<b1> ^val <v>) -(<b1> ^val { <v> <=> <loc> }) --> (<ss> ^done 1)}");
    agent->RunSelf(4);
    std::string s1Quiescence = agent->ExecuteCommandLine("print S1 -d 1");
    assertTrue_msg("Quiescence justification with ungrounded <=>/STI failed: " + s1Quiescence,
                   s1Quiescence.find("^done 1") != std::string::npos);

    for (const char* cmMode : {"never", "always"})
    {
        tearDown(false);
        setUp();
        agent->ExecuteCommandLine("excise --all");
        agent->ExecuteCommandLine((std::string("chunk ") + cmMode).c_str());
        agent->ExecuteCommandLine("epmem --set learning on");
        agent->ExecuteCommandLine("epmem --set trigger dc");
        agent->ExecuteCommandLine("smem --enable");
        agent->ExecuteCommandLine(
            "sp {init*propose (state <s> ^superstate nil -^world) --> (<s> ^operator <o> +) (<o> ^name init)}\n"
            "sp {init*apply (state <s> ^operator.name init) --> "
            "(<s> ^world <w> ^exclusions <ex>) (<ex> ^skip true) (<w> ^objects <objs> ^rel <r1>) "
            "(<objs> ^object <b1> <b2>) (<b1> ^type ball ^name red) (<b2> ^type slot ^name top) "
            "(<r1> ^argument1 <b1> ^argument2 <b2>)}\n"
            "sp {work*propose1 (state <s> ^superstate nil ^world <w> -^won) --> (<s> ^operator <o1> +) (<o1> ^name op1)}\n"
            "sp {work*propose2 (state <s> ^superstate nil ^world <w> -^won) --> (<s> ^operator <o2> +) (<o2> ^name op2)}\n"
            "sp {work*apply1 (state <s> ^operator.name op1) --> (<s> ^won yes)}\n"
            "sp {sub*setup (state <s> ^impasse tie ^superstate <ss>) (<ss> ^world <orig-w> ^exclusions <ex>) --> "
            "(<s> ^copy-manager <cm> ^world <new-w>) (<new-w> ^duplicate-of <orig-w>) "
            "(<cm> ^copy-job <cj> ^origin-symbols <os>) (<cj> ^origin <orig-w> ^destination <new-w> ^exclusions <ex>) "
            "(<cm> ^copy-correspondence <cc>) (<cc> ^original <orig-w> ^destination <new-w>) (<os> ^symbol <orig-w> ^<orig-w> <cj>)}\n"
            "sp {cm*crawl (state <s> ^copy-manager <cm>) (<cm> ^origin-symbols <os>) (<os> ^symbol <s0> ^<s0> <job>) "
            "-(<job> ^exclusions.<a>) (<s0> ^{ <a> <> duplicate-of } { <v> <=> <s0> }) --> (<os> ^symbol <v> ^<v> <job>)}\n"
            "sp {cm*make-dest (state <s> ^copy-manager <cm>) (<cm> ^origin-symbols <os>) (<os> ^symbol <s0>) "
            "-{(<cm> ^copy-job.origin <s0>)} --> (<cm> ^copy-correspondence <cc>) (<cc> ^original <s0> ^destination <ns>)}\n"
            "sp {cm*sym-sym (state <s> ^copy-manager <cm>) (<cm> ^origin-symbols <os> ^copy-correspondence <c1> <c2>) "
            "(<c1> ^original <p> ^destination <cp>) (<c2> ^original <ch> ^destination <cc>) (<p> ^{ <a> <> duplicate-of } <ch>) "
            "-{(<os> ^<p> <job>) (<job> ^exclusions.<a>)} --> (<cp> ^<a> <cc>)}\n"
            "sp {cm*sym-const (state <s> ^copy-manager <cm>) (<cm> ^copy-correspondence <c1> ^origin-symbols <os>) "
            "(<c1> ^original <p> ^destination <cp>) (<p> ^{ <a> <> duplicate-of } <ch>) -(<p> ^<a> { <ch> <=> <p> }) "
            "-{(<os> ^<p> <job>) (<job> ^exclusions.<a>)} --> (<cp> ^<a> <ch>)}\n"
            "sp {sub*return (state <s> ^impasse tie ^superstate <ss> ^world <nw>) (<nw> ^rel <nr> ^objects.object <nb>) "
            "(<nr> ^argument1 <nb>) (<nb> ^name red) (<ss> ^operator <o> +) (<o> ^name op1) --> (<ss> ^operator <o> >)}");
        assertTrue_msg("Failed to source copy-manager rules", agent->GetLastCommandLineResult());
        agent->RunSelf(6);
        std::string s1Won = agent->ExecuteCommandLine("print S1 -d 1");
        assertTrue_msg(std::string("copy-manager under chunk ") + cmMode + " + EpMem ON failed: " + s1Won,
                       s1Won.find("^won yes") != std::string::npos);
    }

    // Multi-level bottom-up chunking (S3 -> S2 -> S1) + NCC conjunctive test with ungrounded STIs
    // + variable-less negated relational/conjunctive tests and reorderer saved-test interaction
    for (const char* mode : {"always", "never"})
    {
        tearDown(false);
        setUp();
        agent->ExecuteCommandLine("excise --all");
        agent->ExecuteCommandLine((std::string("chunk ") + mode).c_str());
        agent->ExecuteCommandLine(
            "sp {s1*elab (state <s> ^superstate nil) --> (<s> ^box <b1> ^a 2 ^b 1) (<b1> ^val 7)}\n"
            "sp {s2*elab (state <s> ^impasse no-change ^attribute state ^superstate <s1>) (<s1> ^superstate nil) --> (<s> ^mid <m>)}\n"
            "sp {s3*elab (state <s> ^impasse no-change ^attribute state ^superstate <s2>) (<s2> ^mid <m> ^superstate <s1>) (<s1> ^superstate nil) --> "
            "(<s> ^loc1 <l1> ^loc2 <l2>)}\n"
            "sp {s3*ret (state <s> ^impasse no-change ^attribute state ^superstate <s2> ^loc1 <l1> ^loc2 <l2>) "
            "(<s2> ^mid <m> ^superstate <s1>) (<s1> ^box <b1> ^a { <> <x> <y> } ^b <x>) "
            "(<b1> ^val <v> -^val > 10 -^val { > 10 < 20 } -^empty { <> <l1> <> <l2> }) "
            "-{(<s1> ^box <bx>) (<bx> ^val { <> <l1> <l2> })} "
            "-(<b1> ^val { <v> <=> <l1> }) --> (<s2> ^sub-ok yes)}\n"
            "sp {s2*ret (state <s> ^superstate <s1> ^sub-ok yes) (<s1> ^superstate nil) --> (<s1> ^all-ok yes)}");
        assertTrue_msg("Failed to source multi-level NCC ungrounded-STI rules", agent->GetLastCommandLineResult());
        agent->RunSelf(6);
        std::string s1AllOk = agent->ExecuteCommandLine("print S1 -d 1");
        assertTrue_msg(std::string("mode=") + mode + " failed multi-level NCC ungrounded-STI chunk/justification: " + s1AllOk,
                       s1AllOk.find("^all-ok yes") != std::string::npos);
    }

    // EBC stale-support defect: when an i-supported WME initially has two supporting preferences and its recorded
    // creator retracts while another preference still sustains the WME, trace_locals must resolve to the live
    // support (both across decision cycles and in the same elaboration wave before decide_non_context_slot runs),
    // while keeping historical support when the WME itself was removed before an o-supported step.
    const std::string staleBaseRules =
        "sp {top*propose*go (state <s> ^superstate nil ^objs -^done) --> (<s> ^operator <o> +) (<o> ^name go)}\n"
        "sp {sub*propose*make (state <s> ^superstate <ss> -^made) --> (<s> ^operator <o> + >) (<o> ^name make)}\n"
        "sp {sub*apply*make*done (state <s> ^operator.name make) --> (<s> ^made true)}\n"
        "sp {sub*apply*make*copy (state <s> ^operator.name make ^superstate.objs <obj>) (<obj> ^color red ^name $ <n>) --> "
        "(<s> ^copy <c>) (<c> ^name <n> ^bad yes)}\n"
        "sp {sub*elaborate*flag (state <s> ^copy <c>) (<c> ^bad yes) --> (<s> ^flag true)}\n"
        "sp {sub*propose*fix (state <s> ^superstate.fix <f> ^copy <c> -^did-fix) (<c> ^name <f> ^bad yes) --> "
        "(<s> ^operator <o> + >) (<o> ^name fix ^target <c>)}\n"
        "sp {sub*apply*fix (state <s> ^operator <o>) (<o> ^name fix ^target <c>) (<c> ^bad yes) --> "
        "(<c> ^bad yes -) (<s> ^did-fix true)}\n";

    tearDown(false);
    setUp();
    agent->ExecuteCommandLine("excise --all");
    agent->ExecuteCommandLine("chunk always");
    agent->ExecuteCommandLine("explain all on");
    agent->ExecuteCommandLine(
        ("sp {top*init (state <s> ^superstate nil) --> (<s> ^objs <a> <b> ^fix a) (<a> ^name a ^color red) (<b> ^name b ^color red)}\n" +
         staleBaseRules +
         "sp {sub*propose*finish (state <s> ^flag true) --> (<s> ^operator <o> + <) (<o> ^name finish)}\n"
         "sp {sub*apply*finish (state <s> ^operator.name finish ^did-fix true ^superstate <ss>) --> (<ss> ^done true)}").c_str());
    agent->RunSelf(10);
    std::string staleChunk = agent->ExecuteCommandLine("print --chunks --full");
    assertTrue_msg("EBC backtraced through retracted support and omitted remaining red object b: " + staleChunk,
                   staleChunk.find("^name b") != std::string::npos && staleChunk.find("^name a") != std::string::npos);

    // Verify check-one-object: with learning off and only `a` red (`b` blue), the learned chunk must NOT fire
    tearDown(false);
    setUp();
    agent->ExecuteCommandLine("excise --all");
    agent->ExecuteCommandLine("chunk never");
    agent->ExecuteCommandLine(
        ("sp {top*init (state <s> ^superstate nil) --> (<s> ^objs <a> <b> ^fix a) (<a> ^name a ^color red) (<b> ^name b ^color blue)}\n" +
         staleBaseRules +
         "sp {sub*propose*finish (state <s> ^flag true) --> (<s> ^operator <o> + <) (<o> ^name finish)}\n"
         "sp {sub*apply*finish (state <s> ^operator.name finish ^did-fix true ^superstate <ss>) --> (<ss> ^done true)}\n" +
         staleChunk).c_str());
    agent->RunSelf(10);
    std::string s1CheckOne = agent->ExecuteCommandLine("print S1");
    assertTrue_msg("Learned chunk over-generally produced ^done true when b was blue: " + s1CheckOne,
                   s1CheckOne.find("^done true") == std::string::npos);

    // Same-wave elaboration variant (result fires before retract_instantiation / decide_non_context_slot)
    tearDown(false);
    setUp();
    agent->ExecuteCommandLine("excise --all");
    agent->ExecuteCommandLine("chunk always");
    agent->ExecuteCommandLine(
        ("sp {top*init (state <s> ^superstate nil) --> (<s> ^objs <a> <b> ^fix a) (<a> ^name a ^color red) (<b> ^name b ^color red)}\n" +
         staleBaseRules +
         "sp {sub*elab*finish (state <s> ^flag true ^did-fix true ^superstate <ss>) --> (<ss> ^done true)}").c_str());
    agent->RunSelf(10);
    std::string sameWaveChunk = agent->ExecuteCommandLine("print --chunks --full");
    assertTrue_msg("Same-wave EBC backtraced through pending-retraction support and omitted b: " + sameWaveChunk,
                   sameWaveChunk.find("^name b") != std::string::npos && sameWaveChunk.find("^name a") != std::string::npos);

    // Historical removed-WME o-supported step must still retain its original backtrace support
    tearDown(false);
    setUp();
    agent->ExecuteCommandLine("excise --all");
    agent->ExecuteCommandLine("chunk always");
    agent->ExecuteCommandLine(
        "sp {top*init (state <s> ^superstate nil) --> (<s> ^req-color red)}\n"
        "sp {top*propose*go (state <s> ^superstate nil ^req-color -^done) --> (<s> ^operator <o> +) (<o> ^name go)}\n"
        "sp {sub*elab*temp (state <s> ^superstate <ss> -^step2) (<ss> ^req-color red) --> (<s> ^temp-ok true)}\n"
        "sp {sub*propose*s1 (state <s> ^temp-ok true -^step2) --> (<s> ^operator <o> + >) (<o> ^name s1)}\n"
        "sp {sub*apply*s1 (state <s> ^operator.name s1 ^temp-ok true) --> (<s> ^step2 true)}\n"
        "sp {sub*propose*s2 (state <s> ^step2 true) --> (<s> ^operator <o> +) (<o> ^name s2)}\n"
        "sp {sub*apply*s2 (state <s> ^operator.name s2 ^step2 true ^superstate <ss>) --> (<ss> ^done true)}");
    agent->RunSelf(10);
    std::string histChunk = agent->ExecuteCommandLine("print --chunks --full");
    assertTrue_msg("Historical support of removed local WME behind o-supported step was lost: " + histChunk,
                   histChunk.find("^req-color red") != std::string::npos);

    // Causal monotonicity across o-support: if op1 creates o-supported ^step2 from ^temp-ok (backed by ^req-color red),
    // and ^step2 itself re-asserts ^temp-ok while the initial elaboration retracts (so ^temp-ok never leaves WM!),
    // backtracing op1 must NOT time-travel into the descendant ^step2 preference and drop ^req-color red.
    tearDown(false);
    setUp();
    agent->ExecuteCommandLine("excise --all");
    agent->ExecuteCommandLine("chunk always");
    agent->ExecuteCommandLine("explain all on");
    agent->ExecuteCommandLine(
        "sp {top*init (state <s> ^superstate nil) --> (<s> ^req-color red)}\n"
        "sp {top*propose*go (state <s> ^superstate nil ^req-color -^done) --> (<s> ^operator <o> +) (<o> ^name go)}\n"
        "sp {sub*elab*temp1 (state <s> ^superstate <ss> -^step2) (<ss> ^req-color red) --> (<s> ^temp-ok true)}\n"
        "sp {sub*elab*temp2 (state <s> ^step2 true) --> (<s> ^temp-ok true)}\n"
        "sp {sub*propose*s1 (state <s> ^temp-ok true -^step2) --> (<s> ^operator <o> + >) (<o> ^name s1)}\n"
        "sp {sub*apply*s1 (state <s> ^operator.name s1 ^temp-ok true) --> (<s> ^step2 true)}\n"
        "sp {sub*propose*s2 (state <s> ^step2 true) --> (<s> ^operator <o> +) (<o> ^name s2)}\n"
        "sp {sub*apply*s2 (state <s> ^operator.name s2 ^step2 true ^superstate <ss>) --> (<ss> ^done true)}");
    agent->RunSelf(10);
    std::string noCycleChunk = agent->ExecuteCommandLine("print --chunks --full");
    assertTrue_msg("O-supported step time-traveled into descendant preference and dropped ^req-color red: " + noCycleChunk,
                   noCycleChunk.find("^req-color red") != std::string::npos);

    // Multi-hop historical o-support pinning: elab_mid survives while leaf support shifts from in1 -> in2 before s1 fires,
    // and then in2's leaf support ALSO retracts after s1 fires. s1 must pin in2's preference at firing time without cycles.
    tearDown(false);
    setUp();
    agent->ExecuteCommandLine("excise --all");
    agent->ExecuteCommandLine("chunk always");
    agent->ExecuteCommandLine(
        "sp {top*init (state <s> ^superstate nil) --> (<s> ^in1 red ^in2 blue)}\n"
        "sp {top*propose*go (state <s> ^superstate nil ^in2 -^done) --> (<s> ^operator <o> +) (<o> ^name go)}\n"
        "sp {sub*elab*leaf1 (state <s> ^superstate.in1 red -^phase1) --> (<s> ^leaf true)}\n"
        "sp {sub*elab*leaf2 (state <s> ^superstate.in2 blue -^step2) --> (<s> ^leaf true)}\n"
        "sp {sub*elab*mid (state <s> ^leaf true) --> (<s> ^mid true)}\n"
        "sp {sub*propose*p1 (state <s> ^mid true -^phase1) --> (<s> ^operator <o> + >) (<o> ^name p1)}\n"
        "sp {sub*apply*p1 (state <s> ^operator.name p1) --> (<s> ^phase1 true)}\n"
        "sp {sub*propose*s1 (state <s> ^phase1 true ^mid true -^step2) --> (<s> ^operator <o> + >) (<o> ^name s1)}\n"
        "sp {sub*apply*s1 (state <s> ^operator.name s1 ^mid true) --> (<s> ^step2 true)}\n"
        "sp {sub*propose*s2 (state <s> ^step2 true) --> (<s> ^operator <o> +) (<o> ^name s2)}\n"
        "sp {sub*apply*s2 (state <s> ^operator.name s2 ^step2 true ^superstate <ss>) --> (<ss> ^done true)}");
    agent->RunSelf(12);
    std::string pinnedHistChunk = agent->ExecuteCommandLine("print --chunks --full");
    assertTrue_msg("Multi-hop historical o-support failed to pin live leaf2 (^in2 blue): " + pinnedHistChunk,
                   pinnedHistChunk.find("^in2 blue") != std::string::npos);

    // Identity decoupling across retracted i-support (including shared local upstream identity!):
    // src copies ^in1 <x> -> ^local-in1 <x>; keep and mid1 BOTH copy ^local-in1 <x>, while mid2 copies ^in2 <y>.
    // When mid1 retracts while mid2 sustains (^mid 42), ready (which matched ^mid) must unify with ^in2, NOT stay fused to ^local-in1 / ^in1!
    tearDown(false);
    setUp();
    agent->ExecuteCommandLine("excise --all");
    agent->ExecuteCommandLine("chunk always");
    agent->ExecuteCommandLine(
        "sp {top*init (state <s> ^superstate nil) --> (<s> ^in1 42 ^in2 42)}\n"
        "sp {top*propose*go (state <s> ^superstate nil ^in1 ^in2 -^sum) --> (<s> ^operator <o> +) (<o> ^name go)}\n"
        "sp {sub*elab*src (state <s> ^superstate.in1 <x>) --> (<s> ^local-in1 <x>)}\n"
        "sp {sub*elab*keep (state <s> ^local-in1 <x>) --> (<s> ^keep <x>)}\n"
        "sp {sub*elab*mid1 (state <s> ^local-in1 <x> -^dropped1) --> (<s> ^mid <x>)}\n"
        "sp {sub*elab*mid2 (state <s> ^superstate.in2 <y>) --> (<s> ^mid <y>)}\n"
        "sp {sub*elab*ready (state <s> ^mid <m>) --> (<s> ^ready <m>)}\n"
        "sp {sub*propose*drop (state <s> ^ready <m> -^dropped1) --> (<s> ^operator <o> + >) (<o> ^name drop)}\n"
        "sp {sub*apply*drop (state <s> ^operator.name drop) --> (<s> ^dropped1 true)}\n"
        "sp {sub*propose*fin (state <s> ^dropped1 true ^ready <m> ^keep <k>) --> (<s> ^operator <o> +) (<o> ^name fin)}\n"
        "sp {sub*apply*fin (state <s> ^operator.name fin ^ready <m> ^keep <k> ^superstate <ss>) --> (<ss> ^sum (+ <m> <k>))}");
    agent->RunSelf(10);
    std::string splitIdChunk = agent->ExecuteCommandLine("print --chunks --full");
    // Now run the learned chunk with learning off on distinct values (^in1 10 ^in2 20) -> must compute 30!
    tearDown(false);
    setUp();
    agent->ExecuteCommandLine("excise --all");
    agent->ExecuteCommandLine("chunk never");
    agent->ExecuteCommandLine(
        ("sp {top*init (state <s> ^superstate nil) --> (<s> ^in1 10 ^in2 20)}\n"
         "sp {top*propose*go (state <s> ^superstate nil ^in1 ^in2 -^sum) --> (<s> ^operator <o> +) (<o> ^name go)}\n" +
         splitIdChunk).c_str());
    agent->RunSelf(5);
    std::string splitIdS1 = agent->ExecuteCommandLine("print S1");
    assertTrue_msg("Learned chunk falsely fused ^in1 and ^in2 identities (failed on 10 vs 20): " + splitIdChunk + "\nS1: " + splitIdS1,
                   splitIdS1.find("^sum 30") != std::string::npos);
}

void MiscTests::testRLUpdateAndTemplateDefects()
{
    // #14 & #15: Multiple RL rules supporting an operator each retain their own distinct live preference values;
    //            GQ(lambda) updates the rule's RHS action referent so print --rl reflects the correction
    agent->ExecuteCommandLine("excise --all");
    agent->ExecuteCommandLine("rl --set learning on");
    agent->ExecuteCommandLine("rl --set learning-rate 0.5");
    agent->ExecuteCommandLine("rl --set discount-rate 0.9");
    agent->ExecuteCommandLine("sp {propose-op (state <s> ^superstate nil) --> (<s> ^operator <o> +) (<o> ^name act)}");
    agent->ExecuteCommandLine("sp {rl-1 (state <s> ^superstate nil ^operator <o> +) (<o> ^name act) --> (<s> ^operator <o> = 2.0)}");
    agent->ExecuteCommandLine("sp {rl-2 (state <s> ^superstate nil ^operator <o> + -^never) (<o> ^name act) --> (<s> ^operator <o> = 10.0)}");
    agent->ExecuteCommandLine("sp {apply-op (state <s> ^operator.name act ^reward-link <r>) --> (<s> ^done yes) (<r> ^reward.value 0.0)}");
    agent->ExecuteCommandLine("sp {propose-op2 (state <s> ^superstate nil ^done yes) --> (<s> ^operator <o> + >) (<o> ^name next)}");
    agent->ExecuteCommandLine("sp {rl-next (state <s> ^superstate nil ^operator <o> +) (<o> ^name next) --> (<s> ^operator <o> = 0.0)}");
    agent->RunSelf(2);
    std::string prefs = agent->ExecuteCommandLine("preferences S1 operator --names");
    assertTrue_msg("#14 rl-1 and rl-2 live preferences were clobbered to identical values: " + prefs,
                   prefs.find("-1.000000") != std::string::npos && prefs.find("7.000000") != std::string::npos);

    // #28: RL template rules clear m_sym_to_var_map between instantiations so variables do not collide
    tearDown(false);
    setUp();
    agent->ExecuteCommandLine("excise --all");
    agent->ExecuteCommandLine("rl --set learning on");
    agent->ExecuteCommandLine("sp {tpl :template (state <s> ^operator <o> +) (<o> ^tag <t>) --> (<s> ^operator <o> = 0.0)}");
    agent->ExecuteCommandLine("sp {top-propose (state <s> ^superstate nil) --> (<s> ^operator <o> +) (<o> ^name top-op ^tag t1)}");
    agent->ExecuteCommandLine("sp {sub-propose (state <s> ^superstate <ss>) (<ss> ^operator.name top-op) --> (<s> ^operator <o> +) (<o> ^name sub-op ^tag t2)}");
    agent->RunSelf(3);
    std::string rules = agent->ExecuteCommandLine("print --rl");
    assertTrue_msg("#28 second template rule not generated: " + rules, rules.find("rl*tpl*2") != std::string::npos);
    std::string tpl2 = agent->ExecuteCommandLine("print rl*tpl*2");
    assertTrue_msg("#28 template rule merged operator variables: " + tpl2, tpl2.find("^tag t1") == std::string::npos);

    // #28 across init-soar + MP_chunk_element pool return:
    // After init-soar frees episode 1 identifiers, episode 2 template rules must still give state,
    // operator, and item distinct variables and receive RL updates in episode 3, without leaking chunk_element blocks.
    tearDown(false);
    setUp();
    agent->ExecuteCommandLine("excise --all");
    agent->ExecuteCommandLine("rl --set learning on");
    agent->ExecuteCommandLine("decide indifferent-selection --epsilon-greedy");
    agent->ExecuteCommandLine(
        "sp {test*propose*init (state <s> ^superstate nil -^name) --> (<s> ^operator <o> +) (<o> ^name init)}\n"
        "sp {test*apply*init (state <s> ^operator.name init) --> (<s> ^name test ^item <i1> <i2>) (<i1> ^value 1) (<i2> ^value 2)}\n"
        "sp {test*propose*pick (state <s> ^name test ^item <i>) --> (<s> ^operator <o> + =) (<o> ^name pick ^item <i>)}\n"
        "sp {test*apply*pick (state <s> ^operator.name pick) --> (halt)}\n"
        "sp {test*rl*pick :template (state <s> ^name test ^operator <o> +) (<o> ^name pick ^item <i>) (<i> ^value <v>) --> (<s> ^operator <o> = 0)}");
    agent->ExecuteCommandLine("srand 1");
    agent->ExecuteCommandLine("run");
    agent->ExecuteCommandLine("init-soar");
    agent->ExecuteCommandLine(
        "sp {test*apply*init (state <s> ^operator.name init) --> (<s> ^name test ^item <i1> <i2>) (<i1> ^value 3) (<i2> ^value 4)}");
    agent->ExecuteCommandLine("run");
    std::string pick3 = agent->ExecuteCommandLine("print rl*test*rl*pick*3");
    std::string pick4 = agent->ExecuteCommandLine("print rl*test*rl*pick*4");
    assertTrue_msg("#28 post-init-soar rl*test*rl*pick*3 merged state and item variables: " + pick3,
                   pick3.find("(<i1> ^value 3)") != std::string::npos || pick3.find("(<c1> ^value 3)") != std::string::npos);
    assertTrue_msg("#28 post-init-soar rl*test*rl*pick*4 merged state and item variables: " + pick4,
                   pick4.find("(<i1> ^value 4)") != std::string::npos || pick4.find("(<c1> ^value 4)") != std::string::npos);
    agent->ExecuteCommandLine("init-soar");
    agent->ExecuteCommandLine("run");
    std::string rlAfterEp3 = agent->ExecuteCommandLine("print --rl");
    assertTrue_msg("#28 post-init-soar template rules received 0 updates after episode 3: " + rlAfterEp3,
                   rlAfterEp3.find("rl*test*rl*pick*3  0.000000") == std::string::npos ||
                   rlAfterEp3.find("rl*test*rl*pick*4  0.000000") == std::string::npos);

    // Verify clear_sti_variablization_map returns chunk_element entries to MP_chunk_element (0 pool growth over 1,500 instantiations)
    tearDown(false);
    setUp();
    agent->ExecuteCommandLine("excise --all");
    agent->ExecuteCommandLine("rl --set learning on");
    agent->ExecuteCommandLine(
        "sp {propose*init (state <s> ^superstate nil -^k) --> (<s> ^operator <o> + =) (<o> ^name step ^next 1)}\n"
        "sp {propose*step (state <s> ^k { <k> < 1500 }) --> (<s> ^operator <o> + =) (<o> ^name step ^next (+ <k> 1))}\n"
        "sp {apply*step1 (state <s> -^k ^operator <o>) (<o> ^name step ^next <n>) --> (<s> ^k <n>)}\n"
        "sp {apply*step2 (state <s> ^k <k> ^operator <o>) (<o> ^name step ^next <n>) --> (<s> ^k <k> - <n>)}\n"
        "sp {rl*tpl*pool :template (state <s> ^operator <o> +) (<o> ^name step ^next <n>) --> (<s> ^operator <o> = 0)}");
    agent->ExecuteCommandLine("run 1505");
    std::string memStats = agent->ExecuteCommandLine("stats -m");
    assertTrue_msg("MP_chunk_element leaked blocks across 1,500 template instantiations: " + memStats,
                   memStats.find("chunk_element         32     1023       1") != std::string::npos);

    // Duplicate chunk singleton declaration under chunk never must not leak symbol refcounts on teardown
    tearDown(false);
    setUp();
    agent->ExecuteCommandLine("excise --all");
    agent->ExecuteCommandLine("chunk never");
    agent->ExecuteCommandLine("chunk singleton any custom-singleton-attr any");
    agent->ExecuteCommandLine("chunk singleton any custom-singleton-attr any");

    // #33: Learning a chunk whose single action is a computed numeric-indifferent preference (= (+ 1 <d>)) must not crash
    tearDown(false);
    setUp();
    agent->ExecuteCommandLine("excise --all");
    agent->ExecuteCommandLine("chunk always");
    agent->ExecuteCommandLine(
        "sp {propose*a (state <s> ^superstate nil -^done) --> (<s> ^operator <o> + ^depth 3) (<o> ^name a)}\n"
        "sp {propose*b (state <s> ^superstate nil -^done) --> (<s> ^operator <o> +) (<o> ^name b)}\n"
        "sp {tie*value (state <s> ^impasse tie ^superstate <ss> ^item <o>) (<ss> ^depth <d>) --> (<ss> ^operator <o> = (+ 1 <d>))}\n"
        "sp {apply (state <s> ^operator <o>) --> (<s> ^done t)}");
    assertTrue_msg("#33 failed to source computed numeric preference rules", agent->GetLastCommandLineResult());
    agent->RunSelf(4);
    std::string s1After33 = agent->ExecuteCommandLine("print S1 -d 1");
    assertTrue_msg("#33 computed numeric preference chunk did not complete run: " + s1After33,
                   s1After33.find("^done t") != std::string::npos);
    std::string rlRules33 = agent->ExecuteCommandLine("print --rl");
    assertTrue_msg("#33 computed numeric preference chunk was misclassified as RL rule: " + rlRules33,
                   rlRules33.find("chunk*tie*value") == std::string::npos);
}

void MiscTests::testSMemEpMemWmaDefects()
{
    // #2 & #3: Two states querying SMem in one output phase and rejecting a status WME do not crash or UAF
    agent->ExecuteCommandLine("excise --all");
    agent->ExecuteCommandLine("smem --enable");
    agent->ExecuteCommandLine("smem --add { (<a1> ^type item ^name alpha) (<a2> ^type item ^name beta) }");
    agent->ExecuteCommandLine("sp {top-propose (state <s> ^superstate nil) --> (<s> ^operator <o> +) (<o> ^name wait)}");
    agent->ExecuteCommandLine("sp {both-query (state <s> ^smem.command <c>) --> (<c> ^query <q>) (<q> ^type item)}");
    agent->ExecuteCommandLine("sp {reject-status (state <s> ^smem.result <r>) (<r> ^success <q>) --> (<r> ^success <q> -)}");
    agent->RunSelf(3);
    std::string s1 = agent->ExecuteCommandLine("print S1 -d 3");
    assertTrue_msg("#2/#3 SMem dual-state query failed", s1.find("^retrieved") != std::string::npos);

    // #7 & #17 & S1: Deterministic smem --add LTI numbering, comma-separated base-incremental-threshes,
    //                and store-new with link-to-new-ltm yes allocating a fresh LTI
    tearDown(false);
    setUp();
    agent->ExecuteCommandLine("excise --all");
    agent->ExecuteCommandLine("smem --enable");
    // 9.6.5 single-integer toggle semantics on default {10}: 2 -> {2, 10}, 10 -> {2}, 2 -> {}
    agent->ExecuteCommandLine("smem --set base-incremental-threshes 2");
    std::string toggleAdd = agent->ExecuteCommandLine("smem --get base-incremental-threshes");
    assertTrue_msg("9.6.5 single-int toggle failed to keep 10 when adding 2: " + toggleAdd,
                   toggleAdd.find("2") != std::string::npos && toggleAdd.find("10") != std::string::npos);
    agent->ExecuteCommandLine("smem --set base-incremental-threshes 10");
    std::string toggleRem10 = agent->ExecuteCommandLine("smem --get base-incremental-threshes");
    assertTrue_msg("9.6.5 single-int toggle failed to remove 10: " + toggleRem10,
                   toggleRem10.find("2") != std::string::npos && toggleRem10.find("10") == std::string::npos);
    agent->ExecuteCommandLine("smem --set base-incremental-threshes 2");
    std::string toggleEmpty = agent->ExecuteCommandLine("smem --get base-incremental-threshes");
    assertTrue_msg("9.6.5 single-int toggle failed to empty set: " + toggleEmpty,
                   toggleEmpty.find("2") == std::string::npos);
    // Multi-value comma list replaces the set cleanly
    agent->ExecuteCommandLine("smem --set base-incremental-threshes 1,3,7");
    std::string threshes = agent->ExecuteCommandLine("smem --get base-incremental-threshes");
    assertTrue_msg("#17 base-incremental-threshes list parse failed: " + threshes,
                   threshes.find("1") != std::string::npos && threshes.find("3") != std::string::npos && threshes.find("7") != std::string::npos && threshes.find("10") == std::string::npos);
    agent->ExecuteCommandLine("sp {init-store (state <s> ^superstate nil ^smem.command <c>) -{(<s> ^stored)} --> (<s> ^item <x> ^stored 1) (<x> ^val 1) (<c> ^store <x>)}");
    agent->ExecuteCommandLine("sp {store-new-relink (state <s> ^superstate nil ^stored 1 -^stored2 ^item <x> ^smem.command <c> ^smem.result.success) --> "
                              "(<s> ^stored2 1) (<x> ^val 1 - ^val 2) (<c> ^store <x> - ^store-new <x> ^link-to-new-ltm yes)}");
    agent->RunSelf(3);
    std::string ltm = agent->ExecuteCommandLine("print @");
    assertTrue_msg("S1 store-new with link-to-new-ltm yes overwrote @1 instead of creating @2: " + ltm,
                   ltm.find("@1") != std::string::npos && ltm.find("@2") != std::string::npos && ltm.find("^val 1") != std::string::npos && ltm.find("^val 2") != std::string::npos);

    // #23: WMA with petrov-approx on and decay-rate 1 does not produce NaN / immediate forgetting
    tearDown(false);
    setUp();
    agent->ExecuteCommandLine("excise --all");
    agent->ExecuteCommandLine("wma --set activation on");
    agent->ExecuteCommandLine("wma --set petrov-approx on");
    agent->ExecuteCommandLine("wma --set decay-rate 1");
    agent->ExecuteCommandLine("sp {propose-init (state <s> ^superstate nil -^item) --> (<s> ^operator <o> +) (<o> ^name init-item)}");
    agent->ExecuteCommandLine("sp {apply-init (state <s> ^operator.name init-item) --> (<s> ^item <x>) (<x> ^v 1)}");
    agent->ExecuteCommandLine("sp {touch-item (state <s> ^item <x>) (<x> ^v 1) --> (<s> ^operator <o> + =) (<o> ^name step)}");
    agent->RunSelf(15);
    std::string wm_wma = agent->ExecuteCommandLine("print S1 -d 2");
    assertTrue_msg("#23 WMA decay-rate 1 lost item: " + wm_wma, wm_wma.find("^v 1") != std::string::npos);

    // #18 & #31: EpMem preserves STI status on earlier episodes after later SMem store,
    //            and graph-match backtracking restores shared bound_nodes
    tearDown(false);
    setUp();
    agent->ExecuteCommandLine("excise --all");
    agent->ExecuteCommandLine("smem --enable");
    agent->ExecuteCommandLine("epmem --set learning on");
    agent->ExecuteCommandLine("epmem --set trigger dc");
    agent->ExecuteCommandLine("sp {s1-create (state <s> ^superstate nil -^step) --> (<s> ^step 1 ^holder <h>) (<h> ^tag pre-lti)}");
    agent->ExecuteCommandLine("sp {s2-store (state <s> ^step 1 ^holder <h> ^smem.command <sc>) --> (<s> ^step 1 - ^step 2) (<sc> ^store <h>)}");
    agent->ExecuteCommandLine("sp {s3-remove (state <s> ^step 2 ^holder <h> ^smem.command <sc>) --> (<s> ^step 2 - ^step 3 ^holder <h> -) (<sc> ^store <h> -)}");
    agent->ExecuteCommandLine("sp {s4-retrieve (state <s> ^step 3 ^epmem.command <ec>) --> (<s> ^step 3 - ^step 4) (<ec> ^retrieve 2)}");
    agent->RunSelf(5);
    std::string ep_ret = agent->ExecuteCommandLine("print S1 -d 4");
    assertTrue_msg("#18 EpMem rewrote episode 2 STI into @1: " + ep_ret, ep_ret.find("(@1)") == std::string::npos);
}

void MiscTests::testSanitizerAndPushArchitecture()
{
    // Finding #3: CLI settings/stats/timers get_cstring() allocator consistency
    std::string wma_out = agent->ExecuteCommandLine("wm activation");
    assertTrue_msg("wm activation summary failed", wma_out.find("Activation") != std::string::npos);
    std::string wma_stats = agent->ExecuteCommandLine("wm activation --stats");
    assertTrue_msg("wm activation --stats failed", wma_stats.find("Forgotten WMEs") != std::string::npos);
    std::string wma_timers = agent->ExecuteCommandLine("wm activation --timers");
    assertTrue_msg("wm activation --timers failed", !wma_timers.empty());
    std::string rl_out = agent->ExecuteCommandLine("rl");
    assertTrue_msg("rl summary failed", rl_out.find("Soar-RL learning") != std::string::npos);
    std::string smem_out = agent->ExecuteCommandLine("smem ?");
    assertTrue_msg("smem ? failed", smem_out.find("Semantic Memory") != std::string::npos);

    // Issue #582: Multi-agent output log does not deny XML/command output on second agent
    sml::Agent* agent2 = kernel->CreateAgent("second-agent");
    assertTrue_msg("Failed to create second-agent", agent2 != nullptr);
    agent->ExecuteCommandLine("output log test_agent1_log.txt");
    std::string s1_agent1 = agent->ExecuteCommandLine("print S1 -d 1");
    std::string s1_agent2 = agent2->ExecuteCommandLine("print S1 -d 1");
    agent->ExecuteCommandLine("output log --close");
    std::remove("test_agent1_log.txt");
    assertTrue_msg("#582 agent1 print S1 was empty when output log active", s1_agent1.find("S1") != std::string::npos);
    assertTrue_msg("#582 agent2 print S1 was denied when agent1 had output log open: " + s1_agent2,
                   s1_agent2.find("S1") != std::string::npos);
    kernel->DestroyAgent(agent2);

    // Issue #585 architectural root cause: rules attempting to overwrite or reject architectural module WMEs
    // (such as ^smem.command or ^epmem.command in an impasse) emit a warning and cannot evict cmd_wme
    tearDown(false);
    setUp();
    agent->ExecuteCommandLine("excise --all");
    agent->ExecuteCommandLine("smem --enable");
    agent->ExecuteCommandLine("epmem --set learning on");
    agent->ExecuteCommandLine("sp {bad-smem-cmd (state <s> ^superstate <ss> ^smem <sm>) --> (<sm> ^command <c>) (<c> ^query <q>)}");
    agent->ExecuteCommandLine("sp {bad-epmem-cmd (state <s> ^superstate <ss> ^epmem <ep>) (<ep> ^command <cmd>) --> (<ep> ^command <cmd> -)}");
    std::string capturedPrint585;
    int printCbId = agent->RegisterForPrintEvent(
        sml::smlEVENT_PRINT,
        [](sml::smlPrintEventId, void* pUserData, sml::Agent*, char const* pMessage)
        {
            if (pMessage) static_cast<std::string*>(pUserData)->append(pMessage);
        },
        &capturedPrint585);
    agent->RunSelf(2);
    agent->UnregisterForPrintEvent(printCbId);
    assertTrue_msg("#585 architectural module slot warning missing: " + capturedPrint585,
                   capturedPrint585.find("Warning: Production bad-smem-cmd attempted to modify architectural module slot") != std::string::npos &&
                   capturedPrint585.find("Warning: Production bad-epmem-cmd attempted to modify architectural module slot") != std::string::npos);
    std::string s2_smem = agent->ExecuteCommandLine("print S2 -d 3");
    assertTrue_msg("#585 architectural ^command WME was lost on S2: " + s2_smem, s2_smem.find("^command C") != std::string::npos);

    // Also verify rejected rogue preferences do NOT linger in s->all_preferences or materialize across transient
    // remove_module_wme / add_module_wme transitions (such as EpMem ^present-id or SVS command ^status):
    agent->ExecuteCommandLine(
        "epmem --set trigger dc\n"
        "sp {propose-ep-step (state <s> ^superstate nil -^ep-step) --> (<s> ^operator <o> +) (<o> ^name ep-step)}\n"
        "sp {apply-ep-rogue (state <s> ^operator.name ep-step ^epmem <ep>) (<ep> ^present-id <pid>) --> "
        "(<ep> ^present-id <pid> - ^present-id 999999) (<s> ^ep-step 1)}");
    agent->RunSelf(2);
    std::string e1_wmes = agent->ExecuteCommandLine("print E1 -d 1");
    std::string e1_prefs = agent->ExecuteCommandLine("preferences E1 present-id --names");
    assertTrue_msg("Rogue o-supported preference materialized on ^present-id across module WME update: " + e1_wmes,
                   e1_wmes.find("999999") == std::string::npos && e1_wmes.find("^present-id") != std::string::npos);
    assertTrue_msg("Rogue preference lingered in module slot preference list: " + e1_prefs,
                   e1_prefs.find("apply-ep-rogue") == std::string::npos && e1_prefs.find("999999") == std::string::npos);

    // Common-cause siblings:
    // 1. smem --query repeated variable in cue (<q> ^left <same> ^right <same>) retains second cue slot
    tearDown(false);
    setUp();
    agent->ExecuteCommandLine("smem --enable");
    agent->ExecuteCommandLine("smem --add { (<x> ^left 1 ^right 2) (<y> ^left 1) }");
    std::string q_repeat = agent->ExecuteCommandLine("smem --query { (<q> ^left <same> ^right <same>) }");
    assertTrue_msg("smem --query dropped repeated variable cue attribute: " + q_repeat,
                   q_repeat.find("@1") != std::string::npos && q_repeat.find("@2") == std::string::npos);

    // 2. Explainer excised contributor rule does not free borrowed excised_production->get_rhs()
    tearDown(false);
    setUp();
    agent->ExecuteCommandLine("excise --all");
    agent->ExecuteCommandLine("chunk always");
    agent->ExecuteCommandLine("explain all on");
    agent->ExecuteCommandLine("sp {sub-contribute (state <s> ^superstate <ss>) (<ss> ^superstate nil) --> (<ss> ^learned-flag yes)}");
    agent->RunSelf(2);
    agent->ExecuteCommandLine("excise sub-contribute");
    std::string chunks_exp = agent->ExecuteCommandLine("explain list-chunks");
    assertTrue_msg("Explainer did not record chunk: " + chunks_exp, chunks_exp.find("chunk") != std::string::npos);
    std::string chunk_trace = agent->ExecuteCommandLine("explain chunk 1");
    assertTrue_msg("Explainer failed to select chunk 1: " + chunk_trace, chunk_trace.find("Now explaining") != std::string::npos);
    std::string exp_first = agent->ExecuteCommandLine("explain instantiation 1");
    std::string exp_second = agent->ExecuteCommandLine("explain instantiation 1");
    assertTrue_msg("Explainer excised rule trace failed on repeated print: " + exp_second,
                   exp_first.find("sub-contribute") != std::string::npos && exp_first == exp_second);

    // 3. Reorderer conjunctive test with no equality subtest ({ > 3 < 10 }) + select-point-closest-to-vector
    tearDown(false);
    setUp();
    agent->ExecuteCommandLine("excise --all");
    agent->ExecuteCommandLine("sp {init-pts (state <s> ^superstate nil) --> (<s> ^val 5 ^pts <pts> ^badpts <bad>) "
                              "(<pts> ^p <p1> ^p <p2>) (<p1> ^x 0 ^y 10 ^id 101) (<p2> ^x 10 ^y 0 ^id 202) "
                              "(<bad> ^p <bp>) (<bp> ^x 5 ^id 999)}");
    agent->ExecuteCommandLine("sp {conj-no-eq (state <s> ^val { > 3 < 10 } ^pts <pts>) --> "
                              "(<s> ^east-id (select-point-closest-to-vector 0 0 90 <pts>) "
                              "^south-id (select-point-closest-to-vector 0 0 180 <pts>))}");
    agent->ExecuteCommandLine("sp {bad-pt-fails-loudly (state <s> ^badpts <bad>) --> "
                              "(<s> ^bad-id (select-point-closest-to-vector 0 0 90 <bad>))}");
    // Also exercise simplify_test default branch (`(state ^superstate nil)`) dummy-variable refcounting
    agent->ExecuteCommandLine("sp {no-state-var (state ^superstate nil) --> (write |dummy-ok|)}");
    assertTrue_msg("Failed to source no-state-var rule", agent->GetLastCommandLineResult());
    agent->RunSelf(2);
    agent->ExecuteCommandLine("excise no-state-var");
    std::string s1_pts = agent->ExecuteCommandLine("print S1 -d 1");
    assertTrue_msg("Conjunctive test without eq or numeric point id failed: " + s1_pts,
                   s1_pts.find("^east-id |202|") != std::string::npos &&
                   s1_pts.find("^south-id |101|") != std::string::npos &&
                   s1_pts.find("^bad-id") == std::string::npos);

    // 4. O(1) p_node_left_removal and multi-level slot preference insertion on high-multiplicity matches
    tearDown(false);
    setUp();
    agent->ExecuteCommandLine("excise --all");
    std::string movesWmes;
    for (int i = 0; i < 160; ++i)
    {
        movesWmes += " ^move m" + std::to_string(i);
    }
    std::string initCmd = "sp {init-many (state <s> ^superstate nil) --> (<s> ^turn <t> ^gate open" + movesWmes + ") (<t> ^white 1 ^black 2)}";
    agent->ExecuteCommandLine(initCmd.c_str());
    agent->ExecuteCommandLine("sp {propose-many (state <s> ^superstate nil ^move <mv>) --> (<s> ^operator <o> +) (<o> ^mv <mv>)}");
    agent->ExecuteCommandLine("sp {cross-elab (state <s> ^turn <t> ^gate open ^move <mv> ^operator <o> +) (<t> ^white <w> ^black <b>) --> (<t> ^pegs-total (+ <b> <w>))}");
    agent->ExecuteCommandLine("sp {s2-elab (state <s> ^impasse tie ^superstate <s1>) (<s1> ^turn <t>) --> (<t> ^pegs-total 3) (<s> ^sub-turn <t>)}");
    agent->ExecuteCommandLine("sp {s3-elab (state <s> ^superstate <s2>) (<s2> ^sub-turn <t> ^move-copy <mv>) --> (<t> ^pegs-total 3)}");
    agent->ExecuteCommandLine("sp {s2-copy-moves (state <s> ^impasse tie ^superstate <s1>) (<s1> ^move <mv>) --> (<s> ^move-copy <mv>)}");
    agent->RunSelf(3);
    std::string turnPrint = agent->ExecuteCommandLine("print T1");
    assertTrue_msg("Cross-product elaboration missing ^pegs-total 3: " + turnPrint,
                   turnPrint.find("^pegs-total 3") != std::string::npos);
    // Retract all 25,600 instantiations via gate removal and excise cleanly
    agent->ExecuteCommandLine("sp {close-gate (state <s> ^superstate nil ^gate open ^turn.pegs-total 3) --> (<s> ^gate open -)}");
    agent->RunSelf(1);
    agent->ExecuteCommandLine("excise cross-elab");

    // 5. Per-match which_assert_list (simultaneous IE + PE matches on one rule where tentative PE match retracts in PROPOSE)
    tearDown(false);
    setUp();
    agent->ExecuteCommandLine("excise --all");
    agent->ExecuteCommandLine("sp {keep-op (state <s> ^superstate nil) --> (<s> ^operator <o> +) (<o> ^name hold) (<s> ^other <x>)}");
    agent->RunSelf(1); // selects operator hold (O1) on S1 and enters next cycle
    sml::Identifier* il = agent->GetInputLink();
    sml::WMElement* trig = il->CreateStringWME("trigger", "go");
    agent->Commit();
    agent->ExecuteCommandLine("sp {open-in-propose (state <s> ^io.input-link.trigger go -^done) --> (<s> ^gate open)}");
    // When ^gate open arrives in PROPOSE, <t>=<o> is IE (I_LIST) while <t>=<x> is PE (O_LIST);
    // adding a second target <o> ensures the last match added to the p-node was I_LIST
    agent->ExecuteCommandLine("sp {mixed-ie-pe (state <s> ^operator <o> ^target <t> ^gate open) --> (<t> ^marked yes)}");
    agent->ExecuteCommandLine("sp {targets (state <s> ^operator <o> ^other <x>) --> (<s> ^target <x> ^target <o>)}");
    agent->ExecuteCommandLine("sp {cancel-in-propose (state <s> ^operator <o> ^gate open) (<o> ^marked yes) --> (<s> ^done yes)}");
    agent->RunSelf(2);
    trig->DestroyWME();
    agent->Commit();
    std::string mixedS1 = agent->ExecuteCommandLine("print S1 -d 2");
    assertTrue_msg("Mixed IE/PE tentative retraction failed: " + mixedS1, mixedS1.find("^done yes") != std::string::npos);

    // 6. Bidirectional p_tok <-> inst link across newly_created_instantiations when excised + MP_token reused in same pass
    tearDown(false);
    setUp();
    agent->ExecuteCommandLine("excise --all");
    agent->ExecuteCommandLine("sp {init (state <s> ^superstate nil) --> (<s> ^a 1 ^b 2)}");
    agent->ExecuteCommandLine("sp {helperA (state <s> ^superstate nil ^io.input-link.go 1 ^a 1) --> (<s> ^ha 1)}");
    agent->ExecuteCommandLine("sp {helperB (state <s> ^superstate nil ^io.input-link.go 1 ^b 2) --> (<s> ^hb 1)}");
    agent->ExecuteCommandLine("sp {rule2 (state <s> ^superstate nil ^io.input-link.go 1 ^b 2) --> "
                              "(<s> ^out2 (cmd excise rule1)) "
                              "(<s> ^out3 (cmd |sp {rule3 (state <s> ^superstate nil ^io.input-link.go 1 ^b 2) --> (<s> ^res3 yes)}|))}");
    agent->ExecuteCommandLine("sp {rule1 (state <s> ^superstate nil ^io.input-link.go 1 ^a 1) --> (<s> ^res1 yes)}");
    sml::WMElement* w_go = agent->GetInputLink()->CreateIntWME("go", 1);
    agent->Commit();
    agent->RunSelf(2);
    std::string excS1 = agent->ExecuteCommandLine("print S1");
    assertTrue_msg("Excised rule1 should not assert i-supported ^res1, while rule3 should assert ^res3: " + excS1,
                   excS1.find("^res1 yes") == std::string::npos && excS1.find("^res3 yes") != std::string::npos);
    w_go->DestroyWME();
    agent->Commit();
    agent->RunSelf(2);
    std::string excS1After = agent->ExecuteCommandLine("print S1");
    assertTrue_msg("rule3 failed to retract ^res3 cleanly after MP_token reuse: " + excS1After,
                   excS1After.find("^res3 yes") == std::string::npos);

    // 7. Duplicate justification in same elaboration pass must not overwrite replacement p_tok or leave zombie WME/justification
    tearDown(false);
    setUp();
    agent->ExecuteCommandLine("excise --all");
    agent->ExecuteCommandLine("chunk never");
    agent->ExecuteCommandLine("sp {init (state <s> ^superstate nil) --> (<s> ^cand 1 ^cand 2)}");
    agent->ExecuteCommandLine("sp {prop (state <s> ^superstate nil ^io.input-link.go 1 ^cand <c>) --> (<s> ^operator <o> +) (<o> ^c <c>)}");
    agent->ExecuteCommandLine("sp {sub*setup (state <s> ^superstate <s1>) --> (<s> ^sub 1 ^sub 2)}");
    agent->ExecuteCommandLine("sp {sub*retA (state <s> ^superstate <s1> ^sub <n>) (<s1> ^io.input-link.go 1) --> (<s1> ^res 1)}");
    w_go = agent->GetInputLink()->CreateIntWME("go", 1);
    agent->Commit();
    agent->RunSelf(3);
    assertTrue_msg("Justification did not create ^res 1", std::string(agent->ExecuteCommandLine("print S1")).find("^res 1") != std::string::npos);
    w_go->DestroyWME();
    agent->Commit();
    agent->RunSelf(3);
    std::string dupJustS1 = agent->ExecuteCommandLine("print S1");
    std::string dupJustLeft = agent->ExecuteCommandLine("print --justifications");
    assertTrue_msg("Duplicate justification left zombie ^res 1 or unexcised justification: " + dupJustS1 + " / " + dupJustLeft,
                   dupJustS1.find("^res 1") == std::string::npos && dupJustLeft.find("justify") == std::string::npos);

    // 8. Postponed assertion retracted mid-pass before restore_postponed_assertions
    tearDown(false);
    setUp();
    agent->ExecuteCommandLine("excise --all");
    agent->ExecuteCommandLine("sp {init (state <s> ^superstate nil) --> (<s> ^cand 1 ^cand 2)}");
    agent->ExecuteCommandLine("sp {prop (state <s> ^superstate nil ^cand <c>) --> (<s> ^operator <o> +) (<o> ^c <c>)}");
    agent->ExecuteCommandLine("sp {s1*change (state <s> ^superstate nil ^io.input-link.go 1) --> (<s> ^s1-active 1)}");
    agent->ExecuteCommandLine("sp {s2*postponed (state <s> ^superstate <s1>) (<s1> ^io.input-link.go 1) --> (<s1> ^from-s2 1)}");
    agent->ExecuteCommandLine("sp {s2*local (state <s> ^superstate <s1>) (<s1> ^io.input-link.go 1) --> (<s> ^excised (cmd excise s2*postponed))}");
    agent->RunSelf(2);
    w_go = agent->GetInputLink()->CreateIntWME("go", 1);
    agent->Commit();
    agent->RunSelf(2);
    assertTrue_msg("Mid-pass excised postponed assertion still fired",
                   std::string(agent->ExecuteCommandLine("print S1")).find("^from-s2 1") == std::string::npos);
    w_go->DestroyWME();
    agent->Commit();

    // 9. Excised non-justification rules release MP_production and documentation strings after instantiation deallocation
    tearDown(false);
    setUp();
    auto getStatsStringsLine = [this]() -> std::string
    {
        std::string stats = agent->ExecuteCommandLine("stats -m");
        std::istringstream iss(stats);
        std::string line;
        while (std::getline(iss, line))
        {
            if (line.find("bytes for strings") != std::string::npos)
            {
                return line;
            }
        }
        return "";
    };
    std::string baselineStrings;
    for (int rnd = 0; rnd < 3; ++rnd)
    {
        for (int i = 0; i < 200; ++i)
        {
            std::string cmd = "sp {r_" + std::to_string(rnd) + "_" + std::to_string(i) +
                              " \"doc " + std::to_string(rnd) + " " + std::to_string(i) +
                              "\" (state <s> ^superstate nil) --> (<s> ^x " + std::to_string(i) + ")}";
            agent->ExecuteCommandLine(cmd.c_str());
        }
        agent->RunSelf(1);
        agent->ExecuteCommandLine("excise --all");
        agent->ExecuteCommandLine("init-soar");
        std::string curStrings = getStatsStringsLine();
        if (rnd == 0)
        {
            baselineStrings = curStrings;
        }
        else
        {
            assertTrue_msg("MP_production / documentation strings leaked across excise --all rounds: " + baselineStrings + " vs " + curStrings,
                           !curStrings.empty() && curStrings == baselineStrings);
        }
    }

    // Part II: CreateKernelInNewThread + CreateRemoteConnection push/wait wakeup
    sml::Kernel* asyncKernel = sml::Kernel::CreateKernelInNewThread(12345);
    assertTrue_msg("Failed to create asyncKernel on port 12345", asyncKernel != nullptr);
    assertFalse_msg("asyncKernel had creation error", asyncKernel->HadError());
    sml::Agent* asyncAgent = asyncKernel->CreateAgent("async-agent");
    assertTrue_msg("Failed to create async-agent", asyncAgent != nullptr);
    std::string echoEmbedded = asyncAgent->ExecuteCommandLine("echo hello-embedded");
    assertTrue_msg("Async embedded command failed: " + echoEmbedded, echoEmbedded.find("hello-embedded") != std::string::npos);

    sml::Kernel* remoteClient = sml::Kernel::CreateRemoteConnection(true, "127.0.0.1", 12345);
    assertTrue_msg("Failed to connect remoteClient to port 12345", remoteClient != nullptr);
    assertFalse_msg("remoteClient had connection error: " + std::string(remoteClient->GetLastErrorDescription()),
                    remoteClient->HadError());
    // Remote client connections must not overwrite Soar_Instance's local embedded Kernel pointer
    assertTrue_msg("CreateRemoteConnection overwrote Soar_Instance::Get_Kernel()",
                   Soar_Instance::Get_Soar_Instance().Get_Kernel() == asyncKernel);
    sml::Agent* remoteAgent = remoteClient->GetAgent("async-agent");
    assertTrue_msg("remoteClient could not find async-agent", remoteAgent != nullptr);
    std::string echoRemote = remoteAgent->ExecuteCommandLine("print S1 -d 1");
    assertTrue_msg("Remote debugger-style print S1 failed: " + echoRemote, echoRemote.find("S1") != std::string::npos);

    // Per-kernel m_pKernelMutex callback invariant:
    // (a) While asyncKernel is mid-run inside an async callback, a separate RemoteConnection (remoteAgent)
    //     cannot sneak a destructive command ("init-soar") in ahead of the active run.
    // (b) While an optimized CreateKernelInCurrentThread(true) kernel is mid-run inside a remote print callback
    //     (where KernelCallbackUnlockScope unlocks ONLY GetGlobalKernelMutex), a second thread calling DirectAddWME_*
    //     on that same kernel is strictly blocked on m_pKernelMutex until the run finishes.
    {
        std::atomic<bool> inAsyncCb{false};
        std::atomic<bool> remoteRanDuringCb{false};
        int guardCbId = asyncAgent->RegisterForRunEvent(
            sml::smlEVENT_BEFORE_INPUT_PHASE,
            [](sml::smlRunEventId, void* pUserData, sml::Agent*, sml::smlPhase)
            {
                auto* flag = static_cast<std::atomic<bool>*>(pUserData);
                flag->store(true);
                sml::Sleep(0, 40);
                flag->store(false);
            },
            &inAsyncCb);
        std::thread remoteIntruder([&]()
        {
            while (!inAsyncCb.load()) { sml::Sleep(0, 1); }
            remoteAgent->ExecuteCommandLine("echo intruder-after-run");
            if (inAsyncCb.load())
            {
                remoteRanDuringCb.store(true);
            }
        });
        asyncAgent->RunSelf(1);
        remoteIntruder.join();
        asyncAgent->UnregisterForRunEvent(guardCbId);
        assertFalse_msg("RemoteConnection executed command mid-callback while asyncAgent was mid-run",
                        remoteRanDuringCb.load());

        sml::Kernel* optSyncKernel = sml::Kernel::CreateKernelInCurrentThread(true, 12347);
        assertTrue_msg("Failed to create optSyncKernel on port 12347", optSyncKernel != nullptr && !optSyncKernel->HadError());
        sml::Agent* optSyncAgent = optSyncKernel->CreateAgent("opt-sync-agent");

        std::atomic<bool> inRemotePrintCb{false};
        std::atomic<bool> directEnteredDuringCb{false};
        std::atomic<bool> remoteSetupDone{false};
        sml::Kernel* remoteOnSync = nullptr;
        sml::Agent* remoteSyncAgent = nullptr;
        int remPrintCb = -1;

        std::thread remoteSetupThread([&]()
        {
            remoteOnSync = sml::Kernel::CreateRemoteConnection(true, "127.0.0.1", 12347);
            if (remoteOnSync && !remoteOnSync->HadError())
            {
                remoteSyncAgent = remoteOnSync->GetAgent("opt-sync-agent");
                if (remoteSyncAgent)
                {
                    remPrintCb = remoteSyncAgent->RegisterForPrintEvent(
                        sml::smlEVENT_PRINT,
                        [](sml::smlPrintEventId, void* pUserData, sml::Agent*, char const*)
                        {
                            auto* flag = static_cast<std::atomic<bool>*>(pUserData);
                            flag->store(true);
                            sml::Sleep(0, 40);
                            flag->store(false);
                        },
                        &inRemotePrintCb,
                        false);
                }
            }
            remoteSetupDone.store(true);
        });
        while (!remoteSetupDone.load())
        {
            optSyncKernel->CheckForIncomingCommands();
            sml::Sleep(0, 1);
        }
        remoteSetupThread.join();
        assertTrue_msg("Failed to attach remoteOnSync to 12347", remoteOnSync != nullptr && !remoteOnSync->HadError() && remoteSyncAgent != nullptr);

        optSyncAgent->ExecuteCommandLine("sp {emit-print (state <s> ^superstate nil) --> (write |hello-remote-cb|)}");

        std::thread directIntruder([&]()
        {
            while (!inRemotePrintCb.load()) { sml::Sleep(0, 1); }
            sml::WMElement* dw = optSyncAgent->GetInputLink()->CreateIntWME("race-check", 7);
            if (inRemotePrintCb.load())
            {
                directEnteredDuringCb.store(true);
            }
            dw->DestroyWME();
        });
        optSyncKernel->RunAllAgents(1);
        directIntruder.join();

        std::atomic<bool> remoteTeardownDone{false};
        std::thread remoteTeardownThread([&]()
        {
            remoteSyncAgent->UnregisterForPrintEvent(remPrintCb);
            remoteOnSync->Shutdown();
            delete remoteOnSync;
            remoteTeardownDone.store(true);
        });
        while (!remoteTeardownDone.load())
        {
            optSyncKernel->CheckForIncomingCommands();
            sml::Sleep(0, 1);
        }
        remoteTeardownThread.join();

        optSyncKernel->Shutdown();
        delete optSyncKernel;
        assertFalse_msg("DirectAddWME entered KernelSML concurrently during remote print callback!",
                        directEnteredDuringCb.load());
    }

    // 16-agent (> old kMaxListSize=10) async SML stress with EpMem ON, concurrent client threads,
    // and DirectAddWME inside smlEVENT_BEFORE_INPUT_PHASE callback (verifying no m_pKernelMutex callback deadlock)
    std::vector<sml::Agent*> manyAgents;
    for (int i = 0; i < 16; ++i)
    {
        sml::Agent* ma = asyncKernel->CreateAgent(("epmem-many-" + std::to_string(i)).c_str());
        assertTrue_msg("Failed to create multi-agent " + std::to_string(i), ma != nullptr);
        ma->ExecuteCommandLine("epmem --set learning on");
        ma->ExecuteCommandLine("sp {step*p (state <s> ^superstate nil) --> (<s> ^operator <o> + =) (<o> ^name tick)}");
        ma->ExecuteCommandLine("sp {step*a (state <s> ^operator.name tick -^c) --> (<s> ^c 1)}");
        ma->ExecuteCommandLine("sp {step*b (state <s> ^operator.name tick ^c <c>) --> (<s> ^c <c> - (+ <c> 1))}");
        manyAgents.push_back(ma);
    }
    int inputCbCount = 0;
    std::string nestedPrint;
    std::string nestedCmdOut;
    int nestedPrintCb = manyAgents[0]->RegisterForPrintEvent(
        sml::smlEVENT_PRINT,
        [](sml::smlPrintEventId, void* pUserData, sml::Agent*, char const* pMsg)
        {
            if (pMsg) static_cast<std::string*>(pUserData)->append(pMsg);
        },
        &nestedPrint,
        false);
    auto cbPair = std::make_pair(&inputCbCount, &nestedCmdOut);
    int runCbId = manyAgents[0]->RegisterForRunEvent(
        sml::smlEVENT_BEFORE_INPUT_PHASE,
        [](sml::smlRunEventId, void* pUserData, sml::Agent* pA, sml::smlPhase)
        {
            auto* pairPtr = static_cast<std::pair<int*, std::string*>*>(pUserData);
            ++(*(pairPtr->first));
            if (pA && *(pairPtr->first) <= 3)
            {
                pA->GetInputLink()->CreateIntWME("tick-cb", *(pairPtr->first));
                pA->Commit();
                // Also invoke nested ExecuteCommandLine (which triggers nested print callback) inside async callback
                *(pairPtr->second) += pA->ExecuteCommandLine("echo nested-cb-ok");
            }
        },
        &cbPair);
    // Also verify cross-parent CreateSharedIdWME deduplication (Bug 1060 symbol check) with EpMem ON
    sml::Identifier* holderA = manyAgents[1]->GetInputLink()->CreateIdWME("holder-a");
    sml::Identifier* holderB = manyAgents[1]->GetInputLink()->CreateIdWME("holder-b");
    sml::Identifier* sharedTarget = holderA->CreateIdWME("entity");
    sml::Identifier* shared1 = holderB->CreateSharedIdWME("peer", sharedTarget);
    sml::Identifier* shared2 = holderB->CreateSharedIdWME("peer", sharedTarget);
    assertTrue_msg("First cross-parent CreateSharedIdWME failed", shared1 != nullptr);
    assertTrue_msg("Duplicate cross-parent CreateSharedIdWME bypassed set check", shared2 == nullptr);
    manyAgents[1]->Commit();

    // Concurrent second CreateKernelInNewThread contending on GetGlobalKernelMutex() with callbacks
    sml::Kernel* asyncKernel2 = sml::Kernel::CreateKernelInNewThread(12346);
    assertTrue_msg("Failed to create asyncKernel2", asyncKernel2 != nullptr);
    sml::Agent* asyncAgent2 = asyncKernel2->CreateAgent("async-agent-2");
    asyncAgent2->ExecuteCommandLine("epmem --set learning on");
    asyncAgent2->ExecuteCommandLine("sp {k2*p (state <s> ^superstate nil) --> (<s> ^operator <o> + =) (<o> ^name tick)}");
    asyncAgent2->ExecuteCommandLine("sp {k2*a (state <s> ^operator.name tick -^c) --> (<s> ^c 1)}");
    asyncAgent2->ExecuteCommandLine("sp {k2*b (state <s> ^operator.name tick ^c <c>) --> (<s> ^c <c> - (+ <c> 1))}");
    int k2CbCount = 0;
    int k2CbId = asyncAgent2->RegisterForRunEvent(
        sml::smlEVENT_BEFORE_INPUT_PHASE,
        [](sml::smlRunEventId, void* pUserData, sml::Agent* pA, sml::smlPhase)
        {
            int* cnt = static_cast<int*>(pUserData);
            ++(*cnt);
            if (pA && *cnt <= 3)
            {
                pA->GetInputLink()->CreateIntWME("k2-cb", *cnt);
                pA->Commit();
            }
        },
        &k2CbCount);

    std::thread k2Runner([&]() { asyncKernel2->RunAllAgents(3); });
    asyncKernel->RunAllAgents(3);
    k2Runner.join();

    asyncAgent2->UnregisterForRunEvent(k2CbId);
    asyncKernel2->Shutdown();
    delete asyncKernel2;

    manyAgents[0]->UnregisterForRunEvent(runCbId);
    manyAgents[0]->UnregisterForPrintEvent(nestedPrintCb);
    assertTrue_msg("Async callback with DirectAddWME + nested ExecuteCommandLine did not fire: got " +
                   std::to_string(inputCbCount) + " k2=" + std::to_string(k2CbCount) + " cmd=" + nestedCmdOut + " print=" + nestedPrint,
                   inputCbCount >= 2 && k2CbCount >= 2 &&
                   nestedCmdOut.find("nested-cb-ok") != std::string::npos &&
                   nestedPrint.find("O1") != std::string::npos);

    std::vector<std::thread> workers;
    std::atomic<int> okCount{0};
    for (int i = 0; i < 16; ++i)
    {
        workers.emplace_back([&, i]()
        {
            std::string res = manyAgents[i]->ExecuteCommandLine("epmem --stats");
            if (res.find("Time") != std::string::npos)
            {
                okCount.fetch_add(1);
            }
        });
    }
    for (auto& th : workers) th.join();
    assertTrue_msg("16-thread concurrent async SML commands dropped ack responses: got " + std::to_string(okCount.load()),
                   okCount.load() == 16);

    remoteClient->Shutdown();
    delete remoteClient;
    assertTrue_msg("Deleting remoteClient or earlier asyncKernel2 did not preserve asyncKernel on Soar_Instance",
                   Soar_Instance::Get_Soar_Instance().Get_Kernel() == asyncKernel);
    asyncKernel->Shutdown();
    delete asyncKernel;
    assertTrue_msg("Deleting asyncKernel did not restore prior active local Kernel on Soar_Instance",
                   Soar_Instance::Get_Soar_Instance().Get_Kernel() == kernel);

    // Part III: Loud clog failure across agents, agent log ownership on DestroyAgent, and invalid path check
    remove("clog-owner-1.txt");
    remove("clog-owner-2.txt");
    agent->ExecuteCommandLine("clog clog-owner-1.txt");
    assertTrue_msg("Primary agent failed to open clog-owner-1.txt", agent->GetLastCommandLineResult());

    sml::Agent* secondLogAgent = kernel->CreateAgent("second-log-agent");
    assertTrue_msg("Failed to create second-log-agent", secondLogAgent != nullptr);
    std::string dupLogRes = secondLogAgent->ExecuteCommandLine("clog clog-owner-2.txt");
    assertFalse_msg("Second agent silently overwrote open log instead of failing loudly: " + dupLogRes,
                    secondLogAgent->GetLastCommandLineResult());

    // Destroying second-log-agent must NOT close primary agent's open log
    kernel->DestroyAgent(secondLogAgent);
    std::string queryLogAfterDestroy = agent->ExecuteCommandLine("clog");
    assertTrue_msg("Destroying non-owning agent closed primary agent's log: " + queryLogAfterDestroy,
                   queryLogAfterDestroy.find("log is on") != std::string::npos ||
                   queryLogAfterDestroy.find("open") != std::string::npos);

    agent->ExecuteCommandLine("clog --close");
    assertTrue_msg("Failed to close clog-owner-1.txt", agent->GetLastCommandLineResult());
    remove("clog-owner-1.txt");
    remove("clog-owner-2.txt");

    agent->ExecuteCommandLine("clog nonexistent_dir_soar_test_99999/impossible.txt");
    assertFalse_msg("clog silently succeeded on non-existent directory path",
                    agent->GetLastCommandLineResult());

    // Pipe-quoted symbols inside `print` WME patterns and CLI lexeme parsing
    tearDown(false);
    setUp();
    agent->ExecuteCommandLine("sp {|pipe prod| (state <s> ^superstate nil) --> "
                              "(<s> ^cell <c1> <c2> <c3>) "
                              "(<c1> ^row 15 ^column 44 ^content not-yet-observed) "
                              "(<c2> ^row 15 ^column 43 ^content |iron bars|) "
                              "(<c3> ^|attr #; two  spaces| |a\\|b|)}");
    assertTrue_msg("Failed to source |pipe prod|", agent->GetLastCommandLineResult());
    agent->RunSelf(1);

    std::string pIron = agent->ExecuteCommandLine("p (* ^content |iron bars|)");
    assertTrue_msg("p (* ^content |iron bars|) failed: " + pIron,
                   pIron.find("^column 43") != std::string::npos &&
                   pIron.find("|iron bars|") != std::string::npos &&
                   pIron.find("No production named") == std::string::npos);

    std::string pBrace = agent->ExecuteCommandLine("p {(* ^content |iron bars|)}");
    assertTrue_msg("p {(* ^content |iron bars|)} failed: " + pBrace,
                   pBrace.find("^column 43") != std::string::npos);

    std::string pSpecial = agent->ExecuteCommandLine("p (* ^|attr #; two  spaces| |a\\|b|)");
    assertTrue_msg("p (* ^|attr #; two  spaces| |a\\|b|) failed: " + pSpecial,
                   pSpecial.find("|attr #; two  spaces|") != std::string::npos &&
                   pSpecial.find("|a\\|b|") != std::string::npos);

    std::string pPipeProd = agent->ExecuteCommandLine("p |pipe prod|");
    assertTrue_msg("p |pipe prod| failed to print pipe-named production: " + pPipeProd,
                   pPipeProd.find("sp {|pipe prod|") != std::string::npos);

    // Justification duplicate-condition merging under `chunk only` & substate identity preservation
    tearDown(false);
    setUp();
    agent->ExecuteCommandLine("chunk only");
    agent->ExecuteCommandLine("sp {j-init (state <s> ^superstate nil) --> (<s> ^world <w> ^operator <o> +) (<w> ^val 1) (<o> ^name j-sub)}");
    agent->ExecuteCommandLine("sp {j-e1 (state <s> ^superstate <ss>) (<ss> ^world <w>) (<w> ^val 1) --> (<s> ^f1 1)}");
    agent->ExecuteCommandLine("sp {j-e2 (state <s> ^superstate <ss>) (<ss> ^world <w>) (<w> ^val 1) --> (<s> ^f2 1)}");
    agent->ExecuteCommandLine("sp {j-e3 (state <s> ^superstate <ss>) (<ss> ^world <w>) (<w> ^val 1) --> (<s> ^f3 1)}");
    agent->ExecuteCommandLine("sp {j-res (state <s> ^superstate <ss> ^f1 1 ^f2 1 ^f3 1) --> (<ss> ^note merged-ok)}");
    agent->RunSelf(3);
    std::string jFull = agent->ExecuteCommandLine("print --justifications --full");
    assertTrue_msg("Expected justification not found: " + jFull, jFull.find("^note merged-ok") != std::string::npos);
    size_t firstWorld = jFull.find("^world W");
    assertTrue_msg("Justification missing ^world condition: " + jFull, firstWorld != std::string::npos);
    assertTrue_msg("Duplicate ^world conditions remained in justification: " + jFull,
                   jFull.find("^world W", firstWorld + 8) == std::string::npos);
    size_t firstVal = jFull.find("^val 1");
    assertTrue_msg("Justification missing ^val 1 condition: " + jFull, firstVal != std::string::npos);
    assertTrue_msg("Duplicate ^val 1 conditions remained in justification: " + jFull,
                   jFull.find("^val 1", firstVal + 6) == std::string::npos);

    // Nested S1 -> S2 (force-learn) -> S3 (justification) with multi-attribute `num`: distinct constant identities
    // (<a>=5, <bb>=5) matching the SAME S1 ground WME (B1 ^num 5) in S3 must NOT merge in S3's justification, so
    // S2's learned chunk generalizes (<b1> ^num <c1> ^num <c2>) when Episode 2 has (^ta 3 ^tb 7 ^num 3 ^num 7).
    tearDown(false);
    setUp();
    agent->ExecuteCommandLine("chunk automatically-create-singletons off");
    agent->ExecuteCommandLine("chunk only");
    agent->ExecuteCommandLine("sp {n-init (state <s> ^superstate nil) --> (<s> ^ep 1 ^ta 5 ^tb 5 ^box <b>) (<b> ^num 5)}");
    agent->ExecuteCommandLine("sp {n-propose-s1 (state <s> ^superstate nil ^ep 1 -^solved) --> (<s> ^operator <o> +) (<o> ^name solve-ep)}");
    agent->ExecuteCommandLine("sp {n-s2-fl (state <s> ^superstate.operator.name solve-ep) --> (force-learn <s>) (<s> ^name eval-space)}");
    agent->ExecuteCommandLine("sp {n-s2-ta (state <s> ^name eval-space ^superstate.ta <a>) --> (<s> ^ta <a>)}");
    agent->ExecuteCommandLine("sp {n-s2-tb (state <s> ^name eval-space ^superstate.tb <bb>) --> (<s> ^tb <bb>)}");
    agent->ExecuteCommandLine("sp {n-s2-propose (state <s> ^name eval-space ^ta ^tb -^sub-ok) --> (<s> ^operator <o> +) (<o> ^name check-box)}");
    agent->ExecuteCommandLine("sp {n-s3-a (state <s> ^superstate <s2>) (<s2> ^name eval-space ^ta <x> ^superstate <s1>) "
                              "(<s1> ^box <box>) (<box> ^num <x>) --> (<s> ^a-ok yes)}");
    agent->ExecuteCommandLine("sp {n-s3-b (state <s> ^superstate <s2>) (<s2> ^name eval-space ^tb <y> ^superstate <s1>) "
                              "(<s1> ^box <box>) (<box> ^num <y>) --> (<s> ^b-ok yes)}");
    agent->ExecuteCommandLine("sp {n-s3-ret (state <s> ^a-ok yes ^b-ok yes ^superstate <s2>) --> (<s2> ^sub-ok yes)}");
    agent->ExecuteCommandLine("sp {n-s2-return (state <s> ^name eval-space ^sub-ok yes ^superstate <s1>) --> (<s1> ^solved yes)}");
    agent->RunSelf(5);
    std::string s1Ep1 = agent->ExecuteCommandLine("print S1");
    assertTrue_msg("Episode 1 did not solve via S2->S3: " + s1Ep1, s1Ep1.find("^solved yes") != std::string::npos);
    std::string learnedChunks = agent->ExecuteCommandLine("print --chunks --full");
    assertTrue_msg("No chunk learned from S2: " + learnedChunks, learnedChunks.find("sp {chunk") != std::string::npos);

    // Episode 2: disable S3 rules; test whether the learned chunk generalizes when ^ta 3 and ^tb 7!
    agent->ExecuteCommandLine("excise n-s3-a");
    agent->ExecuteCommandLine("excise n-s3-b");
    agent->ExecuteCommandLine("excise n-s3-ret");
    agent->ExecuteCommandLine("excise n-s2-return");
    agent->ExecuteCommandLine("excise n-init");
    agent->ExecuteCommandLine("init-soar");
    agent->ExecuteCommandLine("sp {n-init-ep2 (state <s> ^superstate nil) --> (<s> ^ep 1 ^ta 3 ^tb 7 ^box <b>) (<b> ^num 3 ^num 7)}");
    agent->RunSelf(3);
    std::string s1Ep2 = agent->ExecuteCommandLine("print S1");
    assertTrue_msg("Learned chunk over-specialized <x> and <y> through S3 justification: " + s1Ep2 + "\nChunk:\n" + learnedChunks,
                   s1Ep2.find("^solved yes") != std::string::npos);

    // #575: `production optimize-attribute <attr> 1` warns that 1 is already the default
    std::string optOne = agent->ExecuteCommandLine("production optimize-attribute thing 1");
    assertTrue_msg("production optimize-attribute <attr> 1 should succeed with a warning: " + optOne,
                   agent->GetLastCommandLineResult() && optOne.find("Warning:") != std::string::npos);
    std::string optFour = agent->ExecuteCommandLine("production optimize-attribute thing 4");
    assertTrue_msg("production optimize-attribute <attr> 4 should not warn: " + optFour,
                   agent->GetLastCommandLineResult() && optFour.find("Warning:") == std::string::npos);

    // Cross-thread StopAllAgents() / StopSelf() / IsSoarRunning() while DirectRun holds KernelExecutionLock
    // (including RequireSystemStop overriding SuppressSystemStop on cross-thread StopAllAgents)
    {
        tearDown(false);
        setUp();
        agent->ExecuteCommandLine("sp {propose-init-spin (state <s> ^superstate nil -^c) --> (<s> ^operator <o> + >) (<o> ^name init-spin)}");
        agent->ExecuteCommandLine("sp {apply-init-spin (state <s> ^operator.name init-spin ^io.output-link <ol>) --> (<s> ^c 1) (<ol> ^pulse 1)}");
        agent->ExecuteCommandLine("sp {propose-spin (state <s> ^superstate nil ^c <c>) --> (<s> ^operator <o> + =) (<o> ^name tick ^c <c>)}");
        agent->ExecuteCommandLine("sp {apply-spin (state <s> ^operator <o> ^c <c> ^io.output-link <ol>) (<o> ^name tick ^c <c>) (<ol> ^pulse <p>) --> (<s> ^c <c> - (+ <c> 1)) (<ol> ^pulse <p> - (+ <p> 1))}");
        std::atomic<int> enteredDecisions{0};
        std::atomic<bool> sawSystemStop{false};
        int dcCb = agent->RegisterForRunEvent(
            sml::smlEVENT_AFTER_DECISION_CYCLE,
            [](sml::smlRunEventId, void* pUserData, sml::Agent*, sml::smlPhase)
            {
                static_cast<std::atomic<int>*>(pUserData)->fetch_add(1, std::memory_order_release);
            },
            &enteredDecisions);
        int sysStopCb = kernel->RegisterForSystemEvent(
            sml::smlEVENT_SYSTEM_STOP,
            [](sml::smlSystemEventId, void* pUserData, sml::Kernel*)
            {
                static_cast<std::atomic<bool>*>(pUserData)->store(true, std::memory_order_release);
            },
            &sawSystemStop);

        sml::Kernel* testKernel = this->kernel;
        sml::Agent* testAgent = this->agent;
        testKernel->SuppressSystemStop(true);
        std::atomic<bool> sawRunningCrossThread{false};
        std::thread stopperAll([&]()
        {
            while (enteredDecisions.load(std::memory_order_acquire) < 5)
            {
                sml::Sleep(0, 1);
            }
            sawRunningCrossThread.store(testKernel->IsSoarRunning(), std::memory_order_release);
            testKernel->StopAllAgents();
        });
        testKernel->RunAllAgentsForever();
        stopperAll.join();
        testKernel->SuppressSystemStop(false);

        bool stillRunningAfterStop = testKernel->IsSoarRunning();
        assertTrue_msg("Cross-thread IsSoarRunning() returned false during active DirectRun",
                       sawRunningCrossThread.load(std::memory_order_acquire));
        assertTrue_msg("Cross-thread StopAllAgents() failed to override SuppressSystemStop via RequireSystemStop",
                       sawSystemStop.load(std::memory_order_acquire));
        assertFalse_msg("IsSoarRunning() remained true after RunAllAgentsForever() stopped",
                        stillRunningAfterStop);

        // Also verify cross-thread Agent::StopSelf() during Agent::RunSelfForever()
        enteredDecisions.store(0, std::memory_order_release);
        std::thread stopperSelf([&]()
        {
            while (enteredDecisions.load(std::memory_order_acquire) < 5)
            {
                sml::Sleep(0, 1);
            }
            testAgent->StopSelf();
        });
        testAgent->RunSelfForever();
        stopperSelf.join();

        agent->UnregisterForRunEvent(dcCb);
        kernel->UnregisterForSystemEvent(sysStopCb);
        assertTrue_msg("RunSelfForever() + cross-thread StopSelf() did not execute expected decisions",
                       enteredDecisions.load(std::memory_order_acquire) >= 5);
    }
}

void MiscTests::testGDSOtherValueSupport()
{
    // An i-supported WME added to a slot that already holds an o-supported
    // value must not put its own dependencies into the GDS: they do not
    // support any o-supported WME.
    for (const char* mode : {"never", "always"})
    {
        tearDown(false);
        setUp();
        agent->ExecuteCommandLine("excise --all");
        agent->ExecuteCommandLine((std::string("chunk ") + mode).c_str());
        source("gds-other-value-support.soar");
        sml::Identifier* il = agent->GetInputLink();
        il->CreateStringWME("a", "yes");
        sml::StringElement* b = il->CreateStringWME("b", "no");
        agent->Commit();
        agent->RunSelf(3);
        b->Update("yes");
        agent->Commit();
        agent->RunSelf(1);
        std::string wm = agent->ExecuteCommandLine("print S2 -d 1");
        assertTrue_msg(std::string(mode) + ": " + wm, wm.find("^mark persistent") != std::string::npos);
        assertTrue_msg(std::string(mode) + ": " + wm, wm.find("^mark current") != std::string::npos);
        std::string gds = agent->ExecuteCommandLine("print --gds");
        assertTrue_msg(std::string(mode) + ": " + gds, gds.find("^a yes") != std::string::npos);
        assertTrue_msg(std::string(mode) + ": " + gds, gds.find("^b yes") == std::string::npos);
        b->Update("no");
        agent->Commit();
        agent->RunSelf(1);
        std::string stack = agent->ExecuteCommandLine("print --stack");
        assertTrue_msg(std::string(mode) + ": state removed by an i-supported value's dependency\n" + stack,
            stack.find("==>S: S2 ") != std::string::npos);

        // Same-value case: when a reject lifts on a WME that holds both an o-supported
        // preference and an i-supported preference, only the o-supported preference's
        // dependencies belong in the GDS.
        tearDown(false);
        setUp();
        agent->ExecuteCommandLine("excise --all");
        agent->ExecuteCommandLine((std::string("chunk ") + mode).c_str());
        source("gds-other-value-support.soar");
        agent->ExecuteCommandLine(
            "sp {elaborate-mark-persistent-isup :i-support\n"
            " (state <s> ^superstate <top> ^operator.name build)\n"
            " (<top> ^io.input-link <il>) (<il> ^c yes)\n"
            " --> (<s> ^mark persistent +)\n"
            "}\n"
            "sp {hold-reject :i-support\n"
            " (state <s> ^superstate <top>)\n"
            " (<top> ^io.input-link.hold yes)\n"
            " --> (<s> ^mark persistent -)\n"
            "}"
        );
        il = agent->GetInputLink();
        il->CreateStringWME("a", "yes");
        sml::StringElement* c = il->CreateStringWME("c", "yes");
        sml::StringElement* hold = il->CreateStringWME("hold", "yes");
        agent->Commit();
        agent->RunSelf(3);
        hold->Update("no");
        agent->Commit();
        agent->RunSelf(1);
        wm = agent->ExecuteCommandLine("print S2 -d 1");
        assertTrue_msg(std::string(mode) + ": " + wm, wm.find("^mark persistent") != std::string::npos);
        gds = agent->ExecuteCommandLine("print --gds");
        assertTrue_msg(std::string(mode) + ": " + gds, gds.find("^a yes") != std::string::npos);
        assertTrue_msg(std::string(mode) + ": " + gds, gds.find("^c yes") == std::string::npos);
        c->Update("no");
        agent->Commit();
        agent->RunSelf(1);
        stack = agent->ExecuteCommandLine("print --stack");
        assertTrue_msg(std::string(mode) + ": state removed by co-existing i-support on same value\n" + stack,
            stack.find("==>S: S2 ") != std::string::npos);
    }
}
