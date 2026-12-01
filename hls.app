<project xmlns="com.autoesl.autopilot.project" name="mlp" top="mlp_wrapper">
    <includePaths/>
    <libraryPaths/>
    <Simulation>
        <SimFlow name="csim" csimMode="0" lastCsimMode="0"/>
    </Simulation>
    <files xmlns="">
        <file name="../tests/test_mlp_wrapper.cpp" sc="0" tb="1" cflags=" -Wno-unknown-pragmas" csimflags=" -Wno-unknown-pragmas" blackbox="false"/>
        <file name="mlp/wrapper/mlp_wrapper.h" sc="0" tb="false" cflags="" csimflags="" blackbox="false"/>
        <file name="mlp/wrapper/mlp_wrapper.cpp" sc="0" tb="false" cflags="" csimflags="" blackbox="false"/>
        <file name="mlp/compute/mlp.h" sc="0" tb="false" cflags="" csimflags="" blackbox="false"/>
        <file name="mlp/compute/mlp.cpp" sc="0" tb="false" cflags="" csimflags="" blackbox="false"/>
    </files>
    <solutions xmlns="">
        <solution name="solution1" status="active"/>
    </solutions>
</project>

