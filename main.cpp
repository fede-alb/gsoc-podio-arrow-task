// Basic Libraries
#include <iostream>
#include <memory>
#include <string>

// PODIO & EDM4hep Libraries
#include <edm4hep/EventHeaderCollection.h>
#include <podio/Frame.h>
#include <podio/ROOTReader.h>

// Apache Arrow & Parquet Libraries
#include <arrow/api.h>
#include <arrow/io/api.h>
#include <parquet/arrow/writer.h>

int main(int argc, char **argv) {
    // We have to check that the user put the correct command and arguments (./converter input.root output.parquet)
    if (argc != 3) {
        std::cerr << "Use: " << argv[0] << " <input_file.root> <output_file.parquet>\n";
        return 1;
    }

    std::string input_file = argv[1];
    std::string output_file = argv[2];

    // Initialize the PODIO's ROOT reader to take the .root data (in TTree format)
    podio::ROOTReader reader;
    // Open the input file
    reader.openFile(input_file);
    // Number of entries (number of simulated collisions)
    size_t num_events = reader.getEntries("events");

    // Initialize Arrow's Builders
    arrow::UInt64Builder eventNumberBuilder;
    arrow::UInt32Builder runNumberBuilder;
    arrow::UInt64Builder timeStampBuilder;
    arrow::DoubleBuilder weightBuilder;

    // We have to iterate every event, in order to put its properties in the respective Builder
    for (size_t i = 0; i < num_events; ++i) {
        // Wrap the raw data of the i-th entry into a PODIO Frame
        podio::Frame frame(reader.readEntry("events", i));

        // Here, we extract the i-th "EventHeader" collection
        const auto &headers = frame.get<edm4hep::EventHeaderCollection>("EventHeader");

        // If the event is valid (isValid() is deprecated, so we use hasID() instead)
        if (headers.hasID()) {
            for (const auto &header : headers) {
                // THE CONVERSION: we add every property of the event in the respective Builder
                // The PARQUET_THROW_NOT_OK is a pragma to check the correct execution of the Append function
                PARQUET_THROW_NOT_OK(eventNumberBuilder.Append(header.getEventNumber()));
                PARQUET_THROW_NOT_OK(runNumberBuilder.Append(header.getRunNumber()));
                PARQUET_THROW_NOT_OK(timeStampBuilder.Append(header.getTimeStamp()));
                PARQUET_THROW_NOT_OK(weightBuilder.Append(header.getWeight()));
            }
        }
    }

    // In order to put the Builders in the final table, we initialize the Array's Arrow...
    std::shared_ptr<arrow::Array> eventNumberArray;
    std::shared_ptr<arrow::Array> runNumberArray;
    std::shared_ptr<arrow::Array> timeStampArray;
    std::shared_ptr<arrow::Array> weightArray;

    // ...from the Builders just created
    PARQUET_THROW_NOT_OK(eventNumberBuilder.Finish(&eventNumberArray));
    PARQUET_THROW_NOT_OK(runNumberBuilder.Finish(&runNumberArray));
    PARQUET_THROW_NOT_OK(timeStampBuilder.Finish(&timeStampArray));
    PARQUET_THROW_NOT_OK(weightBuilder.Finish(&weightArray));

    // Definition of the Arrow's schema (names and types taken from EDM4hep.yaml)
    std::shared_ptr<arrow::Schema> schema =
        arrow::schema({arrow::field("eventNumber", arrow::uint64()), arrow::field("runNumber", arrow::uint32()),
                       arrow::field("timeStamp", arrow::uint64()), arrow::field("weight", arrow::float64())});

    // Arrow's Table init from the schema just created
    std::shared_ptr<arrow::Table> table =
        arrow::Table::Make(schema, {eventNumberArray, runNumberArray, timeStampArray, weightArray});

    // Here, we write the Arrow's Table in the Parquet file provided
    std::shared_ptr<arrow::io::FileOutputStream> outfile;
    PARQUET_ASSIGN_OR_THROW(outfile, arrow::io::FileOutputStream::Open(output_file));

    // Final writing to the output file
    PARQUET_THROW_NOT_OK(parquet::arrow::WriteTable(*table, arrow::default_memory_pool(), outfile));

    // File closing
    PARQUET_THROW_NOT_OK(outfile->Close());

    std::cout << "All Good! Conversion successfully completed: " << output_file << std::endl;

    return 0;
}
