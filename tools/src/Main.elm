module Main exposing (main)
import Html exposing (..)
import Html.Events exposing (..)
import Browser
import String exposing (..)


main = Browser.sandbox { init = init, update = update, view = view }


-- MODEL
type alias Model =
    { counter : Int }


init : Model
init =
    { counter = 0 }


-- UPDATE
type Msg
    = Increment
    | Decrement


update : Msg -> Model -> Model
update msg model =
    case msg of
        Increment ->
            { model | counter = model.counter + 1 }

        Decrement ->
            { model | counter = model.counter - 1 }


-- VIEW
view : Model -> Html Msg
view model =
    div []
        [ button [ onClick Decrement ] [ text "-" ]
        , div [] [ text (fromInt model.counter) ]
        , button [ onClick Increment ] [ text "+" ]
        ]

