#include "ns3/applications-module.h"
#include "ns3/core-module.h"
#include "ns3/flow-monitor-module.h"
#include "ns3/internet-module.h"
#include "ns3/mobility-module.h"
#include "ns3/nr-module.h"
#include "ns3/point-to-point-module.h"
#include "ns3/antenna-module.h"

#include <cmath>
#include <cstdint>
#include <iostream>

using namespace ns3;

NS_LOG_COMPONENT_DEFINE("My5GDatasetExample");

int
main(int argc, char* argv[])
{
    // ============================================================
    // Simulation parameters
    // ============================================================

    uint32_t ueCount = 5;

    double ueDistance = 100.0;       // meters
    double txPower = 30.0;           // dBm
    double frequency = 3.5e9;        // Hz
    double bandwidth = 100e6;        // Hz
    uint16_t numerology = 1;

    bool shadowingEnabled = true;

    double trafficRateMbps = 1000.0;

    Time simTime = Seconds(1.0);
    Time appStartTime = Seconds(0.2);

    // ============================================================
    // Command-line parameters
    // ============================================================

    CommandLine cmd(__FILE__);

    cmd.AddValue("ueCount",
                 "Number of UEs",
                 ueCount);

    cmd.AddValue("ueDistance",
                 "Distance between gNB and UEs [m]",
                 ueDistance);

    cmd.AddValue("txPower",
                 "gNB transmission power [dBm]",
                 txPower);

    cmd.AddValue("frequency",
                 "Carrier frequency [Hz]",
                 frequency);

    cmd.AddValue("bandwidth",
                 "NR bandwidth [Hz]",
                 bandwidth);

    cmd.AddValue("numerology",
                 "NR numerology",
                 numerology);

    cmd.AddValue("shadowing",
                 "Enable shadowing",
                 shadowingEnabled);

    cmd.AddValue("trafficRate",
                 "UDP traffic rate per UE [Mbps]",
                 trafficRateMbps);

    cmd.Parse(argc, argv);

    // ============================================================
    // Create nodes
    // ============================================================

    NodeContainer gnbNodes;
    NodeContainer ueNodes;

    gnbNodes.Create(1);
    ueNodes.Create(ueCount);

    // ============================================================
    // Mobility
    // ============================================================

    MobilityHelper gnbMobility;

    gnbMobility.SetMobilityModel(
        "ns3::ConstantPositionMobilityModel");

    gnbMobility.Install(gnbNodes);

    // gNB at the origin, 10 m high
    gnbNodes.Get(0)
        ->GetObject<MobilityModel>()
        ->SetPosition(Vector(0.0, 0.0, 10.0));


    MobilityHelper ueMobility;

    ueMobility.SetMobilityModel(
        "ns3::ConstantPositionMobilityModel");

    ueMobility.Install(ueNodes);

    /*
     * Put the UEs around the gNB at approximately
     * ueDistance meters.
     *
     * This avoids placing all UEs at exactly the
     * same coordinates.
     */

    for (uint32_t i = 0; i < ueCount; ++i)
    {
        double angle =
            2.0 * M_PI * static_cast<double>(i) /
            static_cast<double>(ueCount);

        double x = ueDistance * std::cos(angle);
        double y = ueDistance * std::sin(angle);

        ueNodes.Get(i)
            ->GetObject<MobilityModel>()
            ->SetPosition(Vector(x, y, 1.5));
    }

    // ============================================================
    // NR helpers
    // ============================================================

    Ptr<NrPointToPointEpcHelper> epcHelper =
        CreateObject<NrPointToPointEpcHelper>();

    Ptr<IdealBeamformingHelper> beamformingHelper =
        CreateObject<IdealBeamformingHelper>();

    Ptr<NrHelper> nrHelper =
        CreateObject<NrHelper>();

    nrHelper->SetEpcHelper(epcHelper);
    nrHelper->SetBeamformingHelper(beamformingHelper);

    // ============================================================
    // NR spectrum configuration
    // ============================================================

    CcBwpCreator ccBwpCreator;

    const uint8_t numCcPerBand = 1;

    CcBwpCreator::SimpleOperationBandConf bandConf(
        frequency,
        bandwidth,
        numCcPerBand);

    OperationBandInfo band =
        ccBwpCreator.CreateOperationBandContiguousCc(
            bandConf);

    // ============================================================
    // 3GPP channel model
    // ============================================================

    Ptr<NrChannelHelper> channelHelper =
        CreateObject<NrChannelHelper>();

    /*
     * UMi = Urban Microcell
     *
     * Default = default channel condition model
     *
     * ThreeGpp = 3GPP channel/pathloss/fading model
     */
    channelHelper->ConfigureFactories(
        "UMi",
        "Default",
        "ThreeGpp");

    /*
     * Update the channel condition every 100 ms.
     */
    channelHelper->SetChannelConditionModelAttribute(
        "UpdatePeriod",
        TimeValue(MilliSeconds(100)));

    /*
     * Enable shadowing.
     */
    channelHelper->SetPathlossAttribute(
        "ShadowingEnabled",
        BooleanValue(shadowingEnabled));

    /*
     * Install the channel into the band.
     */
    channelHelper->AssignChannelsToBands({band});

    BandwidthPartInfoPtrVector allBwps =
        CcBwpCreator::GetAllBwps({band});

    // ============================================================
    // Antennas
    // ============================================================

    nrHelper->SetUeAntennaAttribute(
        "NumRows",
        UintegerValue(2));

    nrHelper->SetUeAntennaAttribute(
        "NumColumns",
        UintegerValue(2));

    nrHelper->SetUeAntennaAttribute(
        "AntennaElement",
        PointerValue(
            CreateObject<IsotropicAntennaModel>()));


    nrHelper->SetGnbAntennaAttribute(
        "NumRows",
        UintegerValue(4));

    nrHelper->SetGnbAntennaAttribute(
        "NumColumns",
        UintegerValue(4));

    nrHelper->SetGnbAntennaAttribute(
        "AntennaElement",
        PointerValue(
            CreateObject<IsotropicAntennaModel>()));

    // ============================================================
    // Beamforming
    // ============================================================

    beamformingHelper->SetAttribute(
        "BeamformingMethod",
        TypeIdValue(
            DirectPathBeamforming::GetTypeId()));

    // ============================================================
    // Install NR devices
    // ============================================================

    NetDeviceContainer gnbDevices =
        nrHelper->InstallGnbDevice(
            gnbNodes,
            allBwps);

    NetDeviceContainer ueDevices =
        nrHelper->InstallUeDevice(
            ueNodes,
            allBwps);

    // ============================================================
    // Configure gNB PHY
    // ============================================================

    NrHelper::GetGnbPhy(
        gnbDevices.Get(0),
        0)
        ->SetAttribute(
            "Numerology",
            UintegerValue(numerology));

    NrHelper::GetGnbPhy(
        gnbDevices.Get(0),
        0)
        ->SetAttribute(
            "TxPower",
            DoubleValue(txPower));

    // ============================================================
    // Internet
    // ============================================================

    InternetStackHelper internet;

    internet.Install(ueNodes);

    auto [remoteHost, remoteHostAddress] =
        epcHelper->SetupRemoteHost(
            "100Gb/s",
            2500,
            Seconds(0));

    Ipv4InterfaceContainer ueIpInterfaces =
        epcHelper->AssignUeIpv4Address(
            ueDevices);

    // ============================================================
    // Attach UEs to gNB
    // ============================================================

    nrHelper->AttachToClosestGnb(
        ueDevices,
        gnbDevices);

    // ============================================================
    // UDP traffic
    // ============================================================

    uint16_t port = 5000;

    UdpServerHelper server(port);

    ApplicationContainer serverApps =
        server.Install(ueNodes);

    /*
     * Convert Mbps into packet interval.

     * Example:
     *
     * 1000 Mbps
     * 1400 byte packets
     *
     * interval =
     * packetSize * 8 / rate
     */

    uint32_t packetSize = 1400;

    double rateBps =
        trafficRateMbps * 1e6;

    double intervalSeconds =
        static_cast<double>(packetSize * 8) /
        rateBps;

    UdpClientHelper client(
        Ipv4Address(),
        port);

    client.SetAttribute(
        "MaxPackets",
        UintegerValue(0xFFFFFFFF));

    client.SetAttribute(
        "PacketSize",
        UintegerValue(packetSize));

    client.SetAttribute(
        "Interval",
        TimeValue(
            Seconds(intervalSeconds)));

    ApplicationContainer clientApps;

    /*
     * One UDP flow per UE.
     */
    for (uint32_t i = 0; i < ueCount; ++i)
    {
        client.SetAttribute(
            "Remote",
            AddressValue(
                InetSocketAddress(
                    ueIpInterfaces.GetAddress(i),
                    port)));

        clientApps.Add(
            client.Install(remoteHost));
    }

    // ============================================================
    // Start/stop applications
    // ============================================================

    serverApps.Start(appStartTime);
    clientApps.Start(appStartTime);

    serverApps.Stop(simTime);
    clientApps.Stop(simTime);

    // ============================================================
    // Flow Monitor
    // ============================================================

    FlowMonitorHelper flowmonHelper;

    NodeContainer endpoints;

    endpoints.Add(remoteHost);
    endpoints.Add(ueNodes);

    Ptr<FlowMonitor> monitor =
        flowmonHelper.Install(endpoints);

    monitor->SetAttribute(
        "DelayBinWidth",
        DoubleValue(0.001));

    monitor->SetAttribute(
        "JitterBinWidth",
        DoubleValue(0.001));

    // ============================================================
    // Run simulation
    // ============================================================

    Simulator::Stop(simTime);

    Simulator::Run();

    // ============================================================
    // Extract results
    // ============================================================

    monitor->CheckForLostPackets();

    FlowMonitor::FlowStatsContainer stats =
        monitor->GetFlowStats();

    double totalThroughput = 0.0;
    double totalDelay = 0.0;

    uint64_t totalTxPackets = 0;
    uint64_t totalRxPackets = 0;

    double flowDuration =
        (simTime - appStartTime).GetSeconds();

    for (auto i = stats.begin();
         i != stats.end();
         ++i)
    {
        const FlowMonitor::FlowStats& flow =
            i->second;

        if (flow.rxPackets > 0)
        {
            double throughput =
                flow.rxBytes * 8.0 /
                flowDuration /
                1e6;

            double delay =
                flow.delaySum.GetSeconds() /
                flow.rxPackets;

            totalThroughput += throughput;
            totalDelay += delay;
        }

        totalTxPackets += flow.txPackets;
        totalRxPackets += flow.rxPackets;
    }

    double averageThroughput = 0.0;
    double averageDelay = 0.0;

    if (ueCount > 0)
    {
        averageThroughput =
            totalThroughput /
            static_cast<double>(ueCount);

        averageDelay =
            totalDelay /
            static_cast<double>(ueCount);
    }

    double packetLoss = 0.0;

    if (totalTxPackets > 0)
    {
        packetLoss =
            100.0 *
            static_cast<double>(
                totalTxPackets - totalRxPackets) /
            static_cast<double>(totalTxPackets);
    }

    // ============================================================
    // MACHINE-READABLE OUTPUT
    // ============================================================

    /*
     * Python will search for this line.
     *
     * Format:
     *
     * DATASET,
     * ueCount,
     * ueDistance,
     * txPower,
     * frequency,
     * bandwidth,
     * numerology,
     * shadowing,
     * throughput,
     * delay,
     * packetLoss
     */

    std::cout
        << "DATASET,"
        << ueCount << ","
        << ueDistance << ","
        << txPower << ","
        << frequency << ","
        << bandwidth << ","
        << numerology << ","
        << (shadowingEnabled ? 1 : 0) << ","
        << averageThroughput << ","
        << averageDelay * 1000.0 << ","
        << packetLoss
        << std::endl;

    Simulator::Destroy();

    return 0;
}